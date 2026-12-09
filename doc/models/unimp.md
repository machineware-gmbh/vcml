# VCML Models: Unimplemented Device
This is a TLM model of a placeholder for hardware that has not been modeled
yet. It accepts every access to its address range, so that software can run
past devices that are missing in a virtual platform, and it reports those
accesses in the log, so that you can see which models are missing:

* reads return zero, writes are ignored, and both respond with
  `TLM_OK_RESPONSE`
* the first read from an address and the first write to an address are each
  reported as a warning, repeated reads or writes of the same address are
  reported as debug messages
* a reset makes the model warn about every address again
* debug accesses, e.g. from a debugger, succeed without being reported

Messages state the kind of access and its offset from the start of the address
range the model is mapped to. For writes they also show the bytes written, in
the order they appear on the bus:

```
unimplemented read from 0x10
unimplemented write of [78 56 34 12] to 0x30
```

----
## Properties
This model has the following properties:

| Property        | Type        | Default    | Description                   |
| --------------- | ----------- | ---------- | ----------------------------- |
| `read_latency`  | `sc_time`   | `0ns`      | Extra read delay              |
| `write_latency` | `sc_time`   | `0ns`      | Extra write delay             |
| `backends`      | `string`    | `<empty>`  | Ignored                       |
| `allow_dmi`     | `bool`      | `true`     | Ignored                       |
| `loglvl`        | `log_level` | `info`     | Logging threshold             |
| `trace_errors`  | `bool`      | `false`    | Report TLM errors             |

The properties `loglvl` and `trace_errors` require [`loggers`](../logging.md).
Set `loglvl` to `debug` to see every access instead of only the first read and
write of each address, or to `error` to silence the model.

----
## Commands
The model supports the following commands during simulation:

| Command       | Description                           |
| ------------- | ------------------------------------- |
| `clist`       | Lists available commands              |
| `cinfo <cmd>` | Shows information about command `cmd` |
| `reset`       | Resets the component                  |
| `abort`       | Aborts the simulation                 |

In order to execute commands, an active VSP session is required. Tools such
as [`viper`](https://www.machineware.de) can be used as a graphical frontend
for running commands via VSP.

----
## Hardware Interface
The following ports and sockets must be connected prior to simulating:

| Port  | Type                  | Description                              |
| ----- | --------------------- | ---------------------------------------- |
| `IN`  |`tlm_target_socket<64>`| Input socket for bus requests            |
| `CLK` |`clk_target_socket`    | Clock input                              |
| `RST` |`gpio_target_socket`   | Reset input                              |

The model can be mapped to the address range of a missing device, or it can be
bound as the default target of a [bus](generic_bus.md), where it receives all
accesses that no other device claims:

```
vcml::generic::bus bus("bus");
vcml::generic::unimp unimp("unimp");
bus.bind_default(unimp.in);
```

The model is registered as `vcml::generic::unimp` and can also be created by
name using `vcml::model`.

----
## Software Interface
The model has no registers. Every address reads as zero and ignores writes.

----
Documentation updated December 2026
