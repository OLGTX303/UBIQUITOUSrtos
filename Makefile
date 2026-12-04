QNX_HOST ?= D:/QNX/qnx800/host/win64/x86_64
QNX_TARGET ?= D:/QNX/qnx800/target/qnx
QCC = "$(QNX_HOST)/usr/bin/qcc.exe" -Vgcc_ntox86_64
CFLAGS = -O2 -Wall -Wextra -I src
OUT = bin
COMMON = src/geometry.c
PROGRAMS = ipc_broker sensor_node actuator_ctrl telemetry_genai_client priority_stress_demo race_condition_demo ipc_blocking_demo
all: $(PROGRAMS:%=$(OUT)/%)
$(OUT):
	mkdir -p $(OUT)
$(OUT)/ipc_broker: src/ipc_broker.c $(COMMON) src/common.h | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/ipc_broker.c $(COMMON) -lm
$(OUT)/sensor_node: src/sensor_node.c $(COMMON) src/common.h | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/sensor_node.c $(COMMON) -lm
$(OUT)/actuator_ctrl: src/actuator_ctrl.c src/common.h | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/actuator_ctrl.c
$(OUT)/telemetry_genai_client: src/telemetry_genai_client.c src/common.h | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/telemetry_genai_client.c
$(OUT)/priority_stress_demo: src/priority_stress_demo.c | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/priority_stress_demo.c
$(OUT)/race_condition_demo: src/race_condition_demo.c | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/race_condition_demo.c
$(OUT)/ipc_blocking_demo: src/ipc_blocking_demo.c | $(OUT)
	$(QCC) $(CFLAGS) -o $@ src/ipc_blocking_demo.c
clean:
	rm -rf $(OUT)
.PHONY: all clean
