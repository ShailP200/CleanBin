# CleanBin -- Smart Multi-Node Trash Monitoring System

CleanBin is a distributed embedded system for monitoring fill levels across a network
of trash bins in real time. Each bin runs its own microcontroller node with an
ultrasonic sensor, and reports data wirelessly to a central controller that displays
bin status, triggers local alerts, and sends cloud notifications when a bin needs
emptying.

## How It Works

- **Child nodes** (one per bin): an Arduino Uno paired with an ESP32 measures distance
  with an HC-SR04 ultrasonic sensor and reports the reading to the central node over
  WiFi/HTTP. Each child also drives a local buzzer alert and has a manual reset button.
- **Central node**: aggregates readings from every child node, displays live status on
  a 16x2 LCD, drives LED/buzzer alerts, and fires an IFTTT webhook to notify maintenance
  staff when a bin reaches capacity.

## Hardware

| Component | Qty | Notes |
|---|---|---|
| Arduino Uno | 1 per bin + 1 central | Main controller for each node |
| ESP32 | 1 per Arduino | Handles WiFi communication |
| HC-SR04 Ultrasonic Sensor | 1 per bin | Fill-level measurement |
| 16x2 LCD Display | 1 (central) | Status display |
| LEDs | As needed | Visual alerts |
| Buzzers | 1 per node | Auditory alerts |
| Pushbuttons | As needed | Manual reset / display toggle |
| Breadboard, resistors, jumper wires | -- | Prototyping |

## Circuit Diagrams

**Central node wiring:**

![Central node circuit](docs/central_circuit.png)

**Child node wiring:**

![Child node circuit](docs/child_circuit.png)

## Setup

1. Open `child_node/child_node.ino` in the Arduino IDE and flash it to each bin's
   Arduino/ESP32 pair.
2. Open `central_node/central_node.ino` and flash it to the central controller.
3. Before flashing either sketch, replace the placeholder values:
   - `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD` in both sketches
   - `YOUR_IFTTT_KEY` in `central_node.ino` (get one from [IFTTT Webhooks](https://ifttt.com/maker_webhooks))
   - The central node's local IP address in each child sketch's endpoint URLs
     (`parentEndpointSensor`, `parentEndpointOn`, `parentEndpointOff`)
4. Power on the central node first, then the child nodes, so each child can reach the
   central node's HTTP server on the local network.

## Alerts

- A bin sounds its local buzzer when its ultrasonic sensor reads 3 inches or less to
  the trash surface.
- The central node lights an LED, sounds its own buzzer, and fires an IFTTT
  notification when it's told a bin is full.
- Maintenance staff can clear an alert with a physical reset button on the bin or from
  the central unit.

## Team

Built for a computer architecture course project by Shail Patel and Deven Patel.
