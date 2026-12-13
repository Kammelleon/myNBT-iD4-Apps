QCC = qcc
CFLAGS = -V4.4.2,gcc_ntox86 -O2 -Wall -Wextra
BUILD = ../../build

.PHONY: all test
all: $(BUILD)/hello_nbt

$(BUILD)/hello_nbt: tools/build/hello_nbt.c
	mkdir -p $(BUILD)
	$(QCC) $(CFLAGS) tools/build/hello_nbt.c -o $(BUILD)/hello_nbt

# Run only in the development VM, never on the vehicle without approval.
test: all
	$(BUILD)/hello_nbt
