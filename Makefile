CC		= gcc
CFLAGS	= -std=c99 -Wall -Wextra -Werror -g
INCLUDE	= -I drivers/stts22h/ -I tests -I third_party/unity
SRCS	= drivers/stts22h/stts22h.c \
			tests/mock_i2c.c \
			tests/test_stts22h.c \
			third_party/unity/unity.c
HEADERS	= drivers/stts22h/stts22h.h \
			tests/mock_i2c.h \
			third_party/unity/unity.h
BUILD_DIR = build
TARGET	= $(BUILD_DIR)/test_runner.exe

ifeq ($(OS),Windows_NT)
	MKDIR = if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)
	RMDIR = if exist $(BUILD_DIR) rmdir /S /Q $(BUILD_DIR)
	RUN = $(subst /,\,$(TARGET))
else
	MKDIR = mkdir -p $(BUILD_DIR)
	RMDIR = rm -rf $(BUILD_DIR)
	RUN = ./$(TARGET)
endif

.PHONY: test clean

test: $(TARGET)
	$(RUN)
	
$(TARGET):	$(SRCS) $(HEADERS)
		$(MKDIR)
		$(CC) $(CFLAGS) $(INCLUDE) $(SRCS) -o $@ 

clean:
	$(RMDIR)