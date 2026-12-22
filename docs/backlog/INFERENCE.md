# Inference

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-56 | P1 | open | st build --inference keeps the old SushiAI DLL after the SushiAI package is rebuilt | After a SushiAI source change, st build --inference leaves bin/sushiai_vision_c.dll identical to the package's DLL |  | `applications/inference/CMakeLists.txt` |  | 2026-12-17 |
