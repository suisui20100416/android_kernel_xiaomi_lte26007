/*
 * memfd_create syscall backport for Linux 3.10 (lte26007).
 *
 * Android 10 ART uses memfd_create() for the dual-view JIT code cache
 * (system_server has rwx_memory_allowed=false and cannot fall back to
 * single-view JIT, so the JIT thread pool crashes without this syscall).
 * libcutils' memfd ashmem fallback also depends on it.
 *
 * Minimal implementation: an unlinked tmpfs (shmem) file descriptor.
 * Watermark/sealing support (MFD_ALLOW_SEALING) is not implemented; the
 * flag is accepted but F_ADD_SEALS is not supported.
 *
 * Based on the upstream 3.17 memfd_create() interface.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2.
 */

#include <linux/err.h>
#include <linux/errno.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/shmem_fs.h>
#include <linux/string.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

#define MFD_CLOEXEC		0x0001U
#define MFD_ALLOW_SEALING	0x0002U
#define MFD_NAME_MAX_LEN	249

SYSCALL_DEFINE2(memfd_create, const char __user *, uname, unsigned int, flags)
{
	char *name;
	struct file *file;
	int fd, error;

	if (flags & ~(MFD_CLOEXEC | MFD_ALLOW_SEALING))
		return -EINVAL;

	name = strndup_user(uname, MFD_NAME_MAX_LEN + 1);
	if (IS_ERR(name))
		return PTR_ERR(name);

	fd = get_unused_fd_flags((flags & MFD_CLOEXEC) ? O_CLOEXEC : 0);
	if (fd < 0) {
		error = fd;
		goto err_name;
	}

	file = shmem_file_setup(name, 0, VM_NORESERVE);
	if (IS_ERR(file)) {
		error = PTR_ERR(file);
		goto err_fd;
	}

	file->f_mode |= FMODE_LSEEK | FMODE_PREAD | FMODE_PWRITE;
	file->f_flags |= O_RDWR | O_LARGEFILE;
	fd_install(fd, file);

	kfree(name);
	return fd;

err_fd:
	put_unused_fd(fd);
err_name:
	kfree(name);
	return error;
}
