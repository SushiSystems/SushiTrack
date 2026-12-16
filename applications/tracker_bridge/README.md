# tracker_bridge

Runs SushiTrack, ByteTrack, OC-SORT and dynamically loaded tracker plugins behind one interface,
`TrackerAdapter`, for the MOT benchmark, `sushitrack_infer` and the Python open ports. It is a
library, not a program.

| File | Holds |
| --- | --- |
| `tracker_adapter.hpp` | `TrackerAdapter`, the interface |
| `sushitrack_adapter.hpp` | `SushiTrackAdapter`, which drives SushiTrack through its public C API, from given parameters or from the defaults overlaid with a configuration file |
| `byte_track_adapter.hpp`, `oc_sort_adapter.hpp` | The reference trackers from `third_party/bytetrack` and `third_party/ocsort`, built from a settings file or from a parsed settings document |
| `throwing_tracker_adapter.hpp` | `ThrowingTrackerAdapter`, an in-memory adapter whose `update` always throws, for the tests of a caller's failure handling |
| `mot_detection.hpp`, `track_result.hpp` | What an adapter takes in and hands back |
| `json_settings.hpp` | Reads the reference trackers' settings from a file or a stream and logs a missing file, a missing section and a key that is not a number |
| `tracker_bridge_log_category.hpp` | `K_TRACKER_BRIDGE_LOG_CATEGORY`, under which the adapters and the C entry points log |
| `bytetrack.json`, `ocsort.json` | Those settings, for the benchmark |
| `tracker_registry.hpp` | `TrackerRegistry`, which builds an adapter from its name; `create_tracker` uses the process-wide one, and a caller may own another |
| `default_trackers.hpp` | `register_default_trackers`, which registers `sushitrack`, `bytetrack` and `ocsort` in a registry |
| `tracker_builder.hpp` | `build_tracker`, which builds the adapter a registry holds under a name and logs a null or unknown name |
| `tracker_plugin_v1.h` | Pure-C ABI (`sushitrack_tracker_plugin_v1`) for dynamically loaded external tracker plugins |
| `shared_library.hpp`, `shared_library_windows.cpp`, `shared_library_linux.cpp` | Platform-split RAII dynamic library loader |
| `plugin_tracker_adapter.hpp`, `plugin_tracker_adapter.cpp` | `PluginTrackerAdapter` and `register_tracker_plugin`, wrapping a `tracker_plugin_v1` DLL/SO as a `TrackerAdapter` |
| `tracker_bridge.h`, `tracker_bridge.cpp` | The C entry points `create_tracker`, `tracker_set_frame_rate_c`, `tracker_process_dt_c`, `tracker_process_c` and `delete_tracker`; no exception leaves an entry point |

The build makes `tracker_adapters`, an interface target `mot_engine` and `sushitrack_infer` link,
`tracker_plugin_loader`, the static plugin loader library, and `tracker_bridge`, the shared library
`bindings/python/sushitrack/ports.py` (`BridgeTrackerPort`) loads with `ctypes`. Both depend on
the shared `sushitrack` library, never on its internals.
