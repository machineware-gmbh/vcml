# VCML Models: Bosch M_CAN
This is a TLM model of the Bosch M_CAN controller, revision 3.3.x. It supports
Classic CAN and CAN FD and stores messages, filters and transmit events in an
external message RAM, which it accesses via its `dma` socket. Create it by
name using `vcml::can::m_can`, optionally followed by the address range of the
message RAM, e.g. `vcml::can::m_can 0x4000..0x7fff`.

The model implements:

* dedicated tx buffers, tx fifo and tx queue with priority handling,
  transmit cancellation, transmit pause and tx event fifo
* acceptance filtering for standard and extended identifiers, both rx fifos
  in blocking and overwrite mode, dedicated rx buffers and high priority
  message handling
* debug on CAN support
* timestamp counter and timeout counter
* bus monitoring mode, restricted operation mode, disabled automatic
  retransmission, clock stop request and both loop back modes
* error counters, error logging, error passive and bus_off state with recovery

----
## Timing
The CAN bit time is derived from the clock at `clk` and the bit timing
registers `NBTP` and `DBTP`. Transmissions occupy the bus for the length of
the frame, so software can observe pending transmission requests, cancel
ongoing transmissions and rely on the priorities of its tx buffers. The frame
length is approximated without stuff bits. Frames are delivered to `can_tx`
when their transmission has completed. If `clk` is off, frames are transmitted
without delay and timestamp and timeout counter do not run.

----
## Limitations
The model works on frames, not on bits. Consequently:

* Protocol errors do not occur on their own: there are no acknowledge, bit,
  stuff or CRC errors and no lost arbitration. Use the command `inject_error`
  to test error handling of your software. Received error frames and CAN FD
  frames that are received while FD operation is disabled are counted as form
  errors.
* The transmitter delay is zero, `PSR.TDCV` reports `TDCR.TDCO`.
* `TEST.TX` has no effect on the bus and edge filtering, protocol exception
  handling and non-ISO operation are configuration only.
* The message RAM never stalls: the RAM watchdog does not expire and bit
  errors are not reported (`IR.WDI`, `IR.BEC` and `IR.BEU` are never set).
* There is no timestamping unit (`CCCR.UTSU` reads as zero) and no external
  timestamp counter (`TSCC.TSS = 2` yields a timestamp of zero).
* Filter event pins are not available.

----
## Properties
This model has the following properties:

| Property        | Type        | Default       | Description              |
| --------------- | ----------- | ------------- | ------------------------ |
| `msg_ram_addr`  | `range`     | `0x0..0x3fff` | Address of message RAM   |
| `read_latency`  | `unsigned`  | `0`           | Read delay in cycles     |
| `write_latency` | `unsigned`  | `0`           | Write delay in cycles    |
| `loglvl`        | `log_level` | `info`        | Logging threshold        |
| `trace_errors`  | `bool`      | `false`       | Report TLM errors        |

The property `msg_ram_addr` holds the address of the message RAM as seen via
the `dma` socket. All start addresses that software programs into the
controller are offsets into this range.

----
## Commands
The model supports the following commands during simulation:

| Command                                | Description                       |
| -------------------------------------- | --------------------------------- |
| `clist`                                | Lists available commands          |
| `cinfo <cmd>`                          | Shows information about `cmd`     |
| `reset`                                | Resets the component              |
| `inject_error <tx\|rx> <count> [lec]`  | Injects CAN protocol errors       |

`inject_error tx <count>` lets the next `count` transmission attempts fail.
Each failed attempt adds eight to the transmit error counter. Failed
transmissions are repeated, unless automatic retransmission is disabled or the
transmission gets cancelled; 32 failed attempts in a row lead to bus_off.
`inject_error rx <count>` reports `count` receive errors right away, each adds
one to the receive error counter. The optional argument `lec` selects the
error code reported via `PSR.LEC`: stuff (1), form (2), ack (3), bit1 (4),
bit0 (5) or crc (6). It defaults to an ack error for `tx` and to a crc error
for `rx`.

----
## Hardware Interface
The following ports and sockets must be connected prior to simulating:

| Port      | Type                    | Description                         |
| --------- | ----------------------- | ----------------------------------- |
| `in`      | `tlm_target_socket`     | Input socket for register access    |
| `dma`     | `tlm_initiator_socket`  | Output socket to the message RAM    |
| `irq0`    | `gpio_initiator_socket` | Interrupt line 0                    |
| `irq1`    | `gpio_initiator_socket` | Interrupt line 1                    |
| `can_tx`  | `can_initiator_socket`  | Sends frames to the CAN bus         |
| `can_rx`  | `can_target_socket`     | Receives frames from the CAN bus    |
| `dma_req` | `gpio_initiator_socket` | Debug on CAN: DMA request, optional |
| `dma_ack` | `gpio_target_socket`    | Debug on CAN: DMA done, optional    |
| `clk`     | `clk_target_socket`     | CAN clock                           |
| `rst`     | `gpio_target_socket`    | Reset                               |

The sockets `dma_req` and `dma_ack` are stubbed if they are left unbound.
Without a pulse on `dma_ack`, the debug message state machine stays in state
`RXF1S.DMS = 3` once a set of debug messages has been received.

----
## Software Interface
The model exposes the following memory mapped registers. Registers marked with
`P` are write protected unless `CCCR.CCE` and `CCCR.INIT` are set. Accesses to
all other addresses below `0x200` read as zero and set `IR.ARA`.

| Name     | Offset | Access | Description                                 |
| -------- | ------ | ------ | ------------------------------------------- |
| `CREL`   | `0x00` | R      | Core Release (3.3.0)                        |
| `ENDN`   | `0x04` | R      | Endian                                      |
| `DBTP`   | `0x0c` | R/W P  | Data Bit Timing & Prescaler                 |
| `TEST`   | `0x10` | R/W P  | Test, needs `CCCR.TEST`                     |
| `RWD`    | `0x14` | R/W P  | RAM Watchdog                                |
| `CCCR`   | `0x18` | R/W    | CC Control                                  |
| `NBTP`   | `0x1c` | R/W P  | Nominal Bit Timing & Prescaler              |
| `TSCC`   | `0x20` | R/W P  | Timestamp Counter Configuration             |
| `TSCV`   | `0x24` | R/W    | Timestamp Counter Value, cleared on write   |
| `TOCC`   | `0x28` | R/W P  | Timeout Counter Configuration               |
| `TOCV`   | `0x2c` | R/W    | Timeout Counter Value, preset on write      |
| `ECR`    | `0x40` | R      | Error Counter, `CEL` is cleared on read     |
| `PSR`    | `0x44` | R      | Protocol Status, changes on read            |
| `TDCR`   | `0x48` | R/W P  | Transmitter Delay Compensation              |
| `IR`     | `0x50` | R/W    | Interrupt flags, write one to clear         |
| `IE`     | `0x54` | R/W    | Interrupt Enable                            |
| `ILS`    | `0x58` | R/W    | Interrupt Line Select                       |
| `ILE`    | `0x5c` | R/W    | Interrupt Line Enable                       |
| `GFC`    | `0x80` | R/W P  | Global Filter Configuration                 |
| `SIDFC`  | `0x84` | R/W P  | Standard ID Filter Configuration            |
| `XIDFC`  | `0x88` | R/W P  | Extended ID Filter Configuration            |
| `XIDAM`  | `0x90` | R/W P  | Extended ID AND Mask                        |
| `HPMS`   | `0x94` | R      | High Priority Message Status                |
| `NDAT1`  | `0x98` | R/W    | New Data 1, write one to clear              |
| `NDAT2`  | `0x9c` | R/W    | New Data 2, write one to clear              |
| `RXF0C`  | `0xa0` | R/W P  | Rx FIFO 0 Configuration                     |
| `RXF0S`  | `0xa4` | R      | Rx FIFO 0 Status                            |
| `RXF0A`  | `0xa8` | R/W    | Rx FIFO 0 Acknowledge                       |
| `RXBC`   | `0xac` | R/W P  | Rx Buffer Configuration                     |
| `RXF1C`  | `0xb0` | R/W P  | Rx FIFO 1 Configuration                     |
| `RXF1S`  | `0xb4` | R      | Rx FIFO 1 Status                            |
| `RXF1A`  | `0xb8` | R/W    | Rx FIFO 1 Acknowledge                       |
| `RXESC`  | `0xbc` | R/W P  | Rx Buffer / FIFO Element Size Configuration |
| `TXBC`   | `0xc0` | R/W P  | Tx Buffer Configuration                     |
| `TXFQS`  | `0xc4` | R      | Tx FIFO/Queue Status                        |
| `TXESC`  | `0xc8` | R/W P  | Tx Buffer Element Size Configuration        |
| `TXBRP`  | `0xcc` | R      | Tx Buffer Request Pending                   |
| `TXBAR`  | `0xd0` | R/W    | Tx Buffer Add Request                       |
| `TXBCR`  | `0xd4` | R/W    | Tx Buffer Cancellation Request              |
| `TXBTO`  | `0xd8` | R      | Tx Buffer Transmission Occurred             |
| `TXBCF`  | `0xdc` | R      | Tx Buffer Cancellation Finished             |
| `TXBTIE` | `0xe0` | R/W    | Tx Buffer Transmission Interrupt Enable     |
| `TXBCIE` | `0xe4` | R/W    | Tx Buffer Cancellation Finished Int. Enable |
| `TXEFC`  | `0xf0` | R/W P  | Tx Event FIFO Configuration                 |
| `TXEFS`  | `0xf4` | R      | Tx Event FIFO Status                        |
| `TXEFA`  | `0xf8` | R/W    | Tx Event FIFO Acknowledge                   |

`CCCR.CCE` can only be set while `CCCR.INIT` is already set, so entering
configuration mode takes two writes. `TXBAR` and `TXBCR` are ignored while
`CCCR.CCE` is set.

----
Documentation updated December 2026
