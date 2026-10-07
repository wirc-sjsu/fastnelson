# FastNelson: accelerated Nelson model from NFDRSv4

Isolated NFDRSv4 Nelson model for multi-CPU and GPU acceleration using OpenACC.

### Dependencies
| Name        | Version     |
| ----------- | ----------- |
| CMake       | >= 3.10     |
| nvc++       | 24.7        |

**Note**: The nvc++ compiler is part of NVIDIA's HPC SDK


### Bulding and Running the Code
1. Import the necessary modules (`cmake` and `nvhpc`)
   
Example:
```bash
module load cmake/3.24.2
module load nvhpc/24.7
```
2. `cd` into `scripts/` and run `install_libs.sh`

3. `cd` into the root directory which is `nelson_model/`
   
4. Create a `build/` directory and `cd` into that using: `mkdir build && cd build`
   
5. Run `cmake` in this directory: `cmake ..`
   
6. Build the project by running `make`
   
7. Create a link to the dataset in the main directory:
   
```bash
ln -sf ../../data/nelson_model_gridded_input_2019.nc input_dfm.nc
```

8. Run the executable: `cd DFM && ./DFM`


### Restart state files
The executable accepts optional positional arguments:

```bash
./DFM [input_file] [output_file] [load_state_file] [save_state_template] [save_state_interval] [restart_mode] [parameter_config_file] [parameter_netcdf_file]
```

- `input_file`: NetCDF weather input file. Defaults to `../../data/input_dfm.nc`.
- `output_file`: NetCDF model output file. Defaults to `../../data/output_dfm.nc`.
- `load_state_file`: Existing restart state file to continue from. Use an empty string (`""`) to start from the beginning of the input file.
- `save_state_template`: Restart-state output filename template. Defaults to `../../data/dfm_state.nc`.
- `save_state_interval`: Save a restart state every N completed timesteps. Use `0` to disable restart-state output.
- `restart_mode`: How to choose the first input timestep when `load_state_file` is provided. Defaults to `after_state_time`.
  - `after_state_time`: find the first input timestamp strictly after the timestamp stored in the restart file. This is recommended when restarting with a new input file that contains only the remaining timestep(s).
  - `first`: ignore the saved timestep index and start at input timestep 0 after loading the state. This is useful when the new input file already starts at the desired restart timestamp.
  - `saved_index`: preserve the old behavior and restart at the saved `completed_timestep + 1` index.
- `parameter_config_file`: Optional text file with constant model parameter overrides. Use an empty string (`""`) to keep constructor defaults.
- `parameter_netcdf_file`: Optional NetCDF file with spatial model parameter variables. Missing variables keep constructor/default or config-file values.

To run all timesteps from the current input file and save a restart file every 24 timesteps:

```bash
cd build/DFM
./DFM ../../data/input_dfm.nc ../../data/output_dfm.nc "" ../../data/dfm_state.nc 24
```

This writes files such as `dfm_state_step000024.nc`, `dfm_state_step000048.nc`, and a final state file if the final timestep is not exactly on the interval. You can also put `{step}` in the template to control the filename location, for example:

```bash
./DFM ../../data/input_dfm.nc ../../data/output_dfm.nc "" ../../data/restart_{step}.nc 24
```

To restart from one of those state files using a new input file that begins at the next desired forcing timestamp, pass the restart file as `load_state_file` and use `first`:

```bash
./DFM ../../data/input_next_day.nc ../../data/output_restart.nc ../../data/dfm_state_step000048.nc ../../data/restart_from_048.nc 24 first
```

If the restart input file contains a longer time range, keep the default `after_state_time` mode (or pass it explicitly) so the code searches the input `Year`/`Month`/`Day`/`Hour` arrays and starts at the first timestamp after the saved state time:

```bash
./DFM ../../data/input_full.nc ../../data/output_restart.nc ../../data/dfm_state_step000048.nc ../../data/restart_from_048.nc 24 after_state_time
```

Use `saved_index` only when restarting with the same input file and timestep indexing as the original run:

```bash
./DFM ../../data/input_dfm.nc ../../data/output_restart.nc ../../data/dfm_state_step000048.nc ../../data/restart_from_048.nc 24 saved_index
```


### Model parameter overrides
By default, the model uses the parameters derived by the `DeadFuelMoisture` constructors. A parameter is changed only if it appears in the optional constant config file or optional spatial NetCDF file.

Constant config files use `parameter=value` for all fuel classes or `fuel_class.parameter=value` for one class:

```text
# applies to all four fuel classes
maximum_local_moisture=0.35

# class-specific overrides
one_hour.adsorption_rate=0.462252733
ten_hour.adsorption_rate=0.079548303
hundred_hour.adsorption_rate=0.06
thousand_hour.adsorption_rate=0.06
```

Supported fuel class prefixes are `one_hour`, `ten_hour`, `hundred_hour`, and `thousand_hour`. Supported parameter names are `adsorption_rate`, `desorption_rate`, `diffusivity_steps`, `maximum_local_moisture`, `moisture_steps`, `planar_heat_transfer_rate`, `rainfall_runoff_factor`, `stick_density`, `stick_length`, `stick_nodes`, `water_film_contribution`, `allow_rainfall2`, `allow_rainstorm`, `pertubate_column`, `ramp_rai0`, and `random_seed`.

The spatial NetCDF file can contain any of those parameter names as variables. Variables may be either `(south_north, west_east)` to apply the same spatial field to all fuel classes or `(fuel_class, south_north, west_east)` for class-specific spatial fields. Missing variables are ignored.

Example using only constant parameters:

```bash
./DFM ../../data/input_dfm.nc ../../data/output_dfm.nc "" ../../data/dfm_state.nc 24 after_state_time ../../data/model_params.txt
```

A sample config that reproduces the hard-coded parameter overrides from the previous `main.cpp` is available at `config/previous_main_model_params.txt`:

```bash
./DFM ../../data/input_dfm.nc ../../data/output_dfm.nc "" ../../data/dfm_state.nc 24 after_state_time ../../config/previous_main_model_params.txt
```

Example using both constant defaults and spatial overrides:

```bash
./DFM ../../data/input_dfm.nc ../../data/output_dfm.nc "" ../../data/dfm_state.nc 24 after_state_time ../../data/model_params.txt ../../data/model_params_spatial.nc
```

### NetCDF shared library runtime errors
If `./DFM` fails with an error like:

```bash
./DFM: error while loading shared libraries: libnetcdf.so.19: cannot open shared object file: No such file or directory
```

then the executable can link against NetCDF at build time, but the dynamic loader cannot find the NetCDF shared libraries at run time. Rebuild after this change so CMake embeds the repository-local library path from `third_party/lib` into the `DFM` executable:

```bash
cd nelson_model
rm -rf build
mkdir build && cd build
cmake ..
make
```

For an already-built executable, you can also fix the current shell session by exporting the library path manually:

```bash
cd nelson_model
export LD_LIBRARY_PATH="$PWD/third_party/lib:$LD_LIBRARY_PATH"
cd build/DFM
./DFM
```

If you installed the dependencies with `scripts/install_libs.sh`, opening a new shell or running `source ~/.bashrc` may also apply the `LD_LIBRARY_PATH` that the install script appended.

### Running on different cores
To run the code on a **Single Core CPU**, use the following flags in the `CMakeLists.txt` file of the `DFM/` sub-module:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=host -gpu=managed -Minfo=accel")
```

To run the code on a **Multi-Core CPU**, use the following flags in 
the `CMakeLists.txt` file:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -acc=multicore -gpu=managed -Minfo=accel")
```

To run the code on a **GPU**, use the following flags in 
the `CMakeLists.txt` file:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w -fast -stdpar=gpu -acc -gpu=managed -Minfo=accel")
```

### Additional Resources:
* [Pseudo Random Number Generation by Lightweight Threads](https://www.openacc.org/blog/pseudo-random-number-generation-lightweight-threads)
* [3 Versatile OpenACC Interoperability Techniques](https://developer.nvidia.com/blog/3-versatile-openacc-interoperability-techniques/)
* [OpenACC Resources](https://www.openacc.org/resources)
