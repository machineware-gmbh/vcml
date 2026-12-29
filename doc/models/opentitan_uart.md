# VCML Models: OpenTitan UART
This is a TLM model of the UART of the OpenTitan project. It has a TX FIFO
for 32 and an RX FIFO for 64 characters, nine interrupt lines and one alert
line.

----
## Properties
This model has the following properties:

| Property        | Type        | Default | Description                     |
| --------------- | ----------- | ------- | ------------------------------- |
| `untimed`       | `bool`      | `false` | Send characters without delay   |
| `read_latency`  | `unsigned`  | `0`     | Read delay in cycles            |
| `write_latency` | `unsigned`  | `0`     | Write delay in cycles           |
| `loglvl`        | `log_level` | `info`  | Logging threshold               |
| `trace_errors`  | `bool`      | `false` | Report TLM errors               |

----
## Hardware Interface
The following ports and sockets must be connected prior to simulating:

| Port                | Type                      | Description              |
| ------------------- | ------------------------- | ------------------------ |
| `in`                | `tlm_target_socket`       | Register access          |
| `serial_tx`         | `serial_initiator_socket` | Sends characters         |
| `serial_rx`         | `serial_target_socket`    | Receives characters      |
| `tx_watermark_irq`  | `gpio_initiator_socket`   | TX FIFO below watermark  |
| `rx_watermark_irq`  | `gpio_initiator_socket`   | RX FIFO at watermark     |
| `tx_empty_irq`      | `gpio_initiator_socket`   | TX FIFO empty            |
| `tx_done_irq`       | `gpio_initiator_socket`   | All characters sent      |
| `rx_overflow_irq`   | `gpio_initiator_socket`   | Character dropped        |
| `rx_frame_err_irq`  | `gpio_initiator_socket`   | Only via `INTR_TEST`     |
| `rx_break_err_irq`  | `gpio_initiator_socket`   | Only via `INTR_TEST`     |
| `rx_timeout_irq`    | `gpio_initiator_socket`   | Only via `INTR_TEST`     |
| `rx_parity_irq`     | `gpio_initiator_socket`   | Only via `INTR_TEST`     |
| `fatal_fault_alert` | `gpio_initiator_socket`   | One pulse per alert      |
| `clk`               | `clk_target_socket`       | UART clock               |
| `rst`               | `gpio_target_socket`      | Reset                    |

----
## Software Interface
The model exposes the following memory mapped registers, all 32 bit wide:

| Name           | Offset | Access | Description                            |
| -------------- | ------ | ------ | -------------------------------------- |
| `INTR_STATE`   | `0x00` | R/W    | Pending interrupts, write one to clear |
| `INTR_ENABLE`  | `0x04` | R/W    | Interrupt enable                       |
| `INTR_TEST`    | `0x08` | W      | Forces interrupts                      |
| `ALERT_TEST`   | `0x0c` | R/W    | Sends a test alert                     |
| `CTRL`         | `0x10` | R/W    | Enables, loopback, parity and `NCO`    |
| `STATUS`       | `0x14` | R      | FIFO and transmitter status            |
| `RDATA`        | `0x18` | R      | Reads from the RX FIFO                 |
| `WDATA`        | `0x1c` | W      | Writes to the TX FIFO                  |
| `FIFO_CTRL`    | `0x20` | R/W    | FIFO reset and watermarks              |
| `FIFO_STATUS`  | `0x24` | R      | FIFO fill levels                       |
| `OVRD`         | `0x28` | R/W    | TX pin override, no effect             |
| `VAL`          | `0x2c` | R      | Oversampled RX values, reads as zero   |
| `TIMEOUT_CTRL` | `0x30` | R/W    | RX timeout, no effect                  |

----
Documentation December 2026
