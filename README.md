# ecmc_plugin_safety

**IMPORTANT: Neither this plugin nor ECMC provides safety-certified functionality.** The plugin is a non-safety-rated interface to an external safety PLC, relay or other safety system. The external safety system must independently implement and validate the required safety functions, including STO or power removal.

![Safety system](docs/safetyplc.png)

## SS1-t interface

The plugin supports coordinated motion ramp-down in an SS1-t architecture. On a ramp-down request it applies the ECMC emergency-stop interlock, monitors standstill and disables axes. The external safety system remains responsible for triggering STO or removing power after its independently configured delay, regardless of the plugin feedback.

![SS1-t](docs/SS1-t.png)

| EtherCAT signal | Direction relative to ECMC | Meaning |
| --- | --- | --- |
| Ramp-down command | Input | 0 = request active |
| Group standstill feedback | Output | 1 = all configured axes at standstill and disabled |
| Velocity-limit command (optional) | Input | 0 = limitation active |

Standstill requires both absolute trajectory velocity and encoder velocity to be at or below the configured rest threshold. Each axis is evaluated and can be disabled independently during ramp-down. Group feedback is asserted only when all group axes are at standstill and disabled; a failed enabled-state read does not count as disabled. This feedback is not a safety-rated standstill confirmation.

## Optional velocity limitation

When active, ECMC receives an external velocity limit of 95% of the configured maximum. The plugin monitors both trajectory and encoder velocity and commands disable when either absolute value reaches or exceeds the configured maximum. Overspeed diagnostics include the sampled velocities, limit and individual violation flags. This is not a certified safely limited speed function.

Velocity-monitored axes are selected during group validation. Axes without a configured maximum are skipped, regardless of their order in the group. All configured axes still participate in standstill and ramp-down.

## Configuration

Load the plugin after ECMC and configure the referenced EtherCAT entries and axes before entering realtime. Replace the example module version with the installed version.

```iocsh
require ecmc_plugin_safety <installed-version>

${SCRIPTEXEC} ${ecmc_plugin_safety_DIR}addSS1Group.cmd "NAME=first,EC_RAMP_DOWN_CMD=ec0.s1.binaryInput08.0,EC_AXES_AT_REST_STAT=ec0.s2.binaryOutput07.0,EC_AXES_LIM_VELO_CMD=ec0.s1.binaryInput07.0,DELAY_MS=500"
${SCRIPTEXEC} ${ecmc_plugin_safety_DIR}addAxisToSafetyGroup.cmd "NAME=first,AX_ID=1,VELO_REST_LIM=1,VELO_MAX_LIM=100"
```

Adapt slave IDs, aliases, axis IDs, thresholds and delay to the actual installation. Values are illustrative, not safety design recommendations.

### addSS1Group.cmd

| Macro | Description |
| --- | --- |
| NAME | Unique group name |
| EC_RAMP_DOWN_CMD | Ramp-down input bit |
| EC_AXES_AT_REST_STAT | Group feedback output bit |
| EC_AXES_LIM_VELO_CMD | Optional velocity-limit input bit; omit or use `empty` to disable |
| DELAY_MS | Delay in milliseconds used by the plugin for emergency deceleration calculation; default 0. Does not configure external STO timing. |

All I/O paths use `ec<master>.s<slave>.<alias>.<bit>` and must refer to the same master within a group. Groups must contain at least one valid axis; duplicate axes within a group are rejected.

Underlying IOC shell command:

```
ecmcAddSS1SafetyGroup(name, rampdown_input, standstill_output, max_velocity_input, delay_ms)
```

### addAxisToSafetyGroup.cmd

| Macro | Description |
| --- | --- |
| NAME | Existing group name |
| AX_ID | ECMC axis index |
| VELO_REST_LIM | Standstill velocity threshold in axis engineering units/s; default 0 |
| VELO_MAX_LIM | Maximum velocity in axis engineering units/s; non-positive disables monitoring; default 0 |

If the group has a velocity-limit input, at least one axis must have a positive maximum velocity. If the input is disabled, no axis may have a positive maximum velocity.

Underlying IOC shell command (argument order matters):

```
ecmcAddAxisToSafetyGroup(group_name, axis_id, rest_velocity, filter_time_ms, max_velocity)
```

The filter time is currently unused; the wrapper passes 0.

## Physical and simulated EtherCAT I/O

The feature branch binds registered ECMC data items through `getEcmcDataItem()` during initialization. Both physical and simulated EtherCAT entries can use the same configuration syntax. Binding validates the live buffer, scalar integer/bit type, bit range and output write permission. Cyclic access uses the bound buffer without a new lookup and preserves neighbouring bits when writing. The implementation assumes native little-endian buffers (Linux x86/ARM).

Simulation is intended for functional regression testing only; it does not validate the external safety system, hardware reaction times or any safety integrity level.

## Integration testing

The opt-in SIMSLIT regression suite in [ecmc_engineering](https://github.com/anderssandstrom/ecmc_engineering) covers open- and closed-loop ramp-down, all-disabled feedback, velocity limiting, overspeed, recovery and virtual-axis interactions, plus coexistence with the DAQ plugin. The combined 24-test suite passed on the feature-branch integration setup. Physical I/O and real-time timing on the target installation require separate verification.

Example (using the matching prebuilt integration image):

```sh
./run_slit_tests.py --prebuilt --image ecmc-dev:local-plugins --safety --case safety --loop both
```

## Historical hardware test results

The following measurements and module versions are retained as historical reference, not as certification or current dependency requirements.

### Ramp-down test
Triggering of e-stop:
* Velo 500mm/s 
* Stop ramp 1200mm/s/s

[Test data](docs/data_log.txt)

![Velocity](docs/velo.png)
![Digital](docs/digital.png)

### Test at Debye

```
libversionShow
require            3.3.1     /gfa/.mounts/sls_ioc/modules/require/3.3.1/R7.0.7/             
misc               2.15.0    /gfa/.mounts/sls_ioc/modules/misc/2.15.0/R7.0.7/               
ecmccfg            safety3   /gfa/.mounts/sls_ioc/modules/ecmccfg/safety3/R7.0.7/           
ECmasterECMC       v1.1.0    /gfa/.mounts/sls_ioc/modules/ECmasterECMC/v1.1.0/R7.0.7/       
calc               3.7.6     /gfa/.mounts/sls_ioc/modules/calc/3.7.6/R7.0.7/                
asyn               4.42.2    /gfa/.mounts/sls_ioc/modules/asyn/4.42.2/R7.0.7/               
motorECMC          7.0.9-ESS /gfa/.mounts/sls_ioc/modules/motorECMC/7.0.9-ESS/R7.0.7/       
ruckig             0.6.3     /gfa/.mounts/sls_ioc/modules/ruckig/0.6.3/R7.0.7/              
ecmc               safety3   /gfa/.mounts/sls_ioc/modules/ecmc/safety3/R7.0.7/              
ecmccomp           0.1.0     /gfa/.mounts/sls_ioc/modules/ecmccomp/0.1.0/R7.0.7/            
ecmc_plugin_safety safety3   /gfa/.mounts/sls_ioc/modules/ecmc_plugin_safety/safety3/R7.0.7/
```

## Direct axis status reads (default)

By default (`SAFETY_DIRECT_STATUS=1` at build time), the plugin binds read-only axis status pointers during validation using ECMC's internal axis table (when available). If the table or pointer is unavailable, it uses the original getters. Set `SAFETY_DIRECT_STATUS=0` and clean rebuild to explicitly select the original getters. Group validation reports the number of axes using each access path. Build against the exact target ECMC headers and library: the internal structure is not a stable cross-version ABI. Status is read at the original call sites; disable, interlock and velocity limit setters still execute every required cycle. The enabled predicate is unchanged (`enabled && enable`). This option does not provide safety-rated drive feedback. Both paths require functional regression testing on the target IOC.
