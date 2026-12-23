#
# Leadcore keypad drivers
#
obj-$(CONFIG_KEYBOARD_COMIP) += comip-keypad.o
obj-$(CONFIG_KEYBOARD_GPIO_COMIP) += comip-keypad-gpio.o

# lte26007: 非量产内核的工厂测试 panic 分支(音量键长按区间即 panic)对
# 正常使用是雷, 量产标志让 gpio-keys 只打印不 panic
ccflags-y += -DBUILD_MASS_PRODUCTION
