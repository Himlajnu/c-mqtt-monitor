# MQTT IoT Monitor

This project was made to run on Linux. It handles telemetry from multiple devices using MQTT and displays their latest readings in a terminal table.

It checks for high temperature, high humidity and low battery. If a reading crosses a threshold, it displays a warning beside the device and publishes a JSON alert message to that device's alert topic.

The monitor subscribes to one wildcard topic pattern. Each device publishes to its own topic within that pattern.

## Dependencies

The C application uses:

- GCC and Make.
- Mosquitto as the MQTT broker.
- libmosquitto as the C MQTT client library.
- cJSON for parsing and creating JSON.
- The C math library and POSIX threads, linked with `-lm` and `-pthread`.

The simulator uses Python 3 and `paho-mqtt>=2.0`.

On Pop!_OS or Ubuntu, install the dependencies with:

```bash
sudo apt update
sudo apt install build-essential mosquitto mosquitto-clients libmosquitto-dev libcjson-dev python3 python3-venv
```

The math library and thread support come with the system toolchain; they do not need separate Python packages.

## Start the broker

```bash
sudo systemctl start mosquitto
systemctl status mosquitto
```

The default connection is `localhost` on port `1883`.

## Run the simulator

Use a separate terminal. From the root of the project, create a virtual environment:

```bash
python3 -m venv .venv
```

Activate it and install the Python dependency:

```bash
source .venv/bin/activate
python -m pip install "paho-mqtt>=2.0"
```

Start the simulator:

```bash
python mqtt_simulator.py
```

It publishes readings for three devices every two seconds. The simulator's broker address and port are set near the top of `mqtt_simulator.py`.

Press Ctrl+C to stop it. Run `deactivate` to leave the virtual environment.

## Build and run the monitor

In another terminal, from the project root:

```bash
make
./iot_monitor -H localhost -P 1883
```

The host and port have defaults, so this also works:

```bash
./iot_monitor
```

To log received telemetry and generated alerts:

```bash
./iot_monitor -H localhost -P 1883 -o monitor.log
```

The log is opened in append mode. Existing entries are kept.

To display help:

```bash
./iot_monitor -h
```

| Option | Description |
| --- | --- |
| `-H HOST` | Broker hostname or IP address. Default: `localhost`. |
| `-P PORT` | Broker port. Default: `1883`. |
| `-o FILE` | Optional file for telemetry and alert logs. |
| `-h` | Display help and exit. |

The terminal table refreshes every 500 ms. MQTT reception runs in a separate thread, and a mutex protects the stored device readings.

Press Ctrl+C to shut down. The monitor disconnects, stops the network thread, releases its resources and closes the log file.

To remove the compiled executable:

```bash
make clean
```

## Topic structure and message format

The topic is the address a device publishes to or the monitor subscribes to. The message format describes the JSON fields sent on that topic. Telemetry and alerts use the following topics and payloads.

### Received telemetry

Devices publish to:

```text
iot/devices/<device_id>/telemetry
```

For example:

```text
iot/devices/sensor_01/telemetry
iot/devices/sensor_02/telemetry
```

The monitor subscribes to `iot/devices/+/telemetry`. The `+` matches one level, which is the device ID here.

Example JSON payload:

```json
{
  "device_id": "sensor_01",
  "temperature": 24.5,
  "humidity": 56.2,
  "battery": 85,
  "timestamp": 1794301200
}
```

Temperature is in degrees Celsius. Humidity and battery are percentages. The timestamp is Unix time in whole seconds. The monitor uses `device_id` from the payload to identify and update the device record.

Required fields are checked before the reading is stored. Invalid messages are reported and skipped.

### Published alerts

Alerts are published to:

```text
iot/devices/<device_id>/alert
```

| Condition | Alert type |
| --- | --- |
| Temperature above 30 C | `HIGH_TEMPERATURE` |
| Humidity above 80% | `HIGH_HUMIDITY` |
| Battery below 20% | `LOW_BATTERY` |

For example, a low-battery reading from `sensor_01` produces this payload on `iot/devices/sensor_01/alert`:

```json
{
  "device_id": "sensor_01",
  "alert": "LOW_BATTERY",
  "value": 15,
  "timestamp": 1794301200
}
```

One reading can produce multiple alerts. Alerts are sent for each new reading that crosses a threshold, rather than on every display refresh. Publishing uses QoS 0 and does not retain messages.

## Testing

### Listen to messages

Start the broker and monitor first. To inspect telemetry from another terminal:

```bash
mosquitto_sub -h localhost -p 1883 -t 'iot/devices/+/telemetry' -v
```

To inspect published alerts:

```bash
mosquitto_sub -h localhost -p 1883 -t 'iot/devices/+/alert' -v
```

### Test the three warning types

With the alert subscriber running, publish these controlled readings. The simulator can be stopped for this test to make the results easier to follow.

```bash
mosquitto_pub -h localhost -p 1883 -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01","temperature":35,"humidity":50,"battery":80,"timestamp":1794301200}'
mosquitto_pub -h localhost -p 1883 -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01","temperature":25,"humidity":90,"battery":80,"timestamp":1794301201}'
mosquitto_pub -h localhost -p 1883 -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01","temperature":25,"humidity":50,"battery":15,"timestamp":1794301202}'
```

Expected: the device row updates, the matching warning appears, and the subscriber receives `HIGH_TEMPERATURE`, `HIGH_HUMIDITY` and `LOW_BATTERY` alerts, respectively. Check the alert's device ID, value, timestamp and topic too.

Repeat with temperature `30`, humidity `80` and battery `20`. None of those boundary values should trigger its respective warning.

### Test malformed and incomplete messages

```bash
mosquitto_pub -h localhost -p 1883 -t 'iot/devices/test_01/telemetry' -m 'not JSON'
mosquitto_pub -h localhost -p 1883 -t 'iot/devices/test_01/telemetry' -m '{"device_id":"test_01"}'
```

Expected: the monitor reports the invalid message, keeps its previous valid readings and continues running. Publish a valid reading afterward to confirm it still processes messages.

### Test reconnection

With the simulator and monitor running, stop the local broker:

```bash
sudo systemctl stop mosquitto
```

The monitor should stay running and report connection loss. Start the broker again:

```bash
sudo systemctl start mosquitto
```

Expected: the monitor reconnects, confirms its subscription again and starts receiving fresh readings. Restart the simulator if needed. The table can still show old readings while disconnected, so check that the values or logged timestamps actually update afterward.

The initial connection behaves differently: if the broker is unavailable when the monitor starts, the monitor exits with an error.

### Check logging and shutdown

Run with `-o monitor.log`, receive telemetry and trigger an alert, then inspect the file:

```bash
tail -n 20 monitor.log
```

Expected: both telemetry and alert entries are present. Stop the monitor with Ctrl+C. It should return to the shell without hanging.

## Limitations
python3.10 -m venv .venv
- The device limit is fixed at 100. It does not grow dynamically. Change `MAX_DEVICES` in `storage.h`, then rebuild and restart the application to increase it. Stored readings are held in memory and are lost on exit.
- Message callbacks run one at a time on the MQTT network thread. The display runs separately, so reception is asynchronous, but there is no worker pool for processing messages in parallel. Heavy callback work would delay later messages.
- Warning thresholds are hardcoded.
- The log file keeps growing. There is no size limit or log rotation.
- Messages use QoS 0, so delivery is not guaranteed. The monitor is not a historical telemetry database.
- The MQTT scenarios listed in the testing section still need to be verified and their results recorded. There is no automated end-to-end test suite. Testing needs setup outside the C application: a running broker, the Python simulator or MQTT command-line tools, and manual checks of the output, logs and published alerts. Reconnection testing also requires stopping and restarting the broker.
