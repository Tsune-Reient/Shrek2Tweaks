# Alt+F4 and Niri close-window comparison

Tested 25 December 2026 in an isolated English game copy on Wine 11.23 with d3d8to9, Xwayland Satellite and nested Niri under headless gamescope. The game selected 1280×800 fullscreen. The test sent synthetic Alt+F4 to the outer display hosting Niri and used Niri IPC to invoke the close-window action bound to Mod+Q. Process checks used the actual game.exe PID identified by working directory, independently of the Wine launcher and Xwayland process.

| ASI | Input | PID | Observed result | Log |
| --- | --- | --- | --- | --- |
| 2.6.1 | Alt+F4 | 19396 | Window and process remained after 12.30 s. The next screenshot shows the menu still open 18 s after input. | oldalt.log (buffered, captured while running) |
| 2.6.1 | Niri close-window | 19396 | Exited after 1.33 s. Closed viewport and appRequestExit(0) logged. | oldmod.log |
| 2.6.2 | Alt+F4 | 20193 | Normal shutdown in 1.31 s | newalt.log |
| 2.6.2 | Alt+F4 | 20515 | Normal shutdown in 1.31 s | menu2alt.log |
| 2.6.2 | Alt+F4 | 20932 | Normal shutdown in 1.31 s | slotsalt.log |
| 2.6.2 | Alt+F4 at matching save slots | 21339 | Normal shutdown in 1.31 s | matchedalt.log |

Times include key synthesis and polling at 100 ms intervals. The old build remained responsive to a subsequent close request. This reproduces an ignored shortcut, without establishing a shutdown deadlock or a Mod+Q failure.
