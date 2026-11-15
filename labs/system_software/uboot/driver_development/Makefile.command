
# 命令对象和驱动对象独立选择，供实验观察缺少驱动的情况。
ifndef CONFIG_SPL_BUILD
obj-$(CONFIG_CMD_NOTE_COUNTER) += note_counter.o
endif
