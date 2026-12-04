#!/bin/sh
set -e
./actuator_ctrl > actuator.log 2>&1 &
ACT=$!
sleep 1
./ipc_broker > broker.log 2>&1 &
BROKER=$!
sleep 1
./telemetry_genai_client > telemetry.log 2>&1 &
./sensor_node > sensor.log 2>&1
wait "$BROKER"
wait "$ACT"
{
  ./race_condition_demo baseline || true
  ./race_condition_demo resolved
  ./ipc_blocking_demo baseline
  ./ipc_blocking_demo resolved
} > concurrency.log 2>&1
echo --- broker ---
cat broker.log
echo --- telemetry ---
cat telemetry.log
echo --- concurrency ---
cat concurrency.log
