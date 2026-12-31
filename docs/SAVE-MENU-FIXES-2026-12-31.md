# Save-menu fixes, 2026-12-31

## Reported issues

* Russian delete confirmation showed a Russian first line and English second line ("TO DELETE SAVED GAME 5?").
* Slot 6 (bottom right) showed the correct cursor/hint but no blue highlighted border, with either mouse or gamepad, both empty and occupied.

## Confirmed causes and fixes

* `SHPageConfirmDelete.InitComponent` (stock SHGame.u serialized function 0x9E020) localizes the base label and then concatenates the slot number and question mark. The persistent English widget dictionary previously matched only exact strings. `language::translated` now recognizes the exact numbered confirmation pattern, resolves HpMenu/menuitems_87 from the selected language pack, and preserves the numeric suffix. English and unrelated/malformed labels are unchanged.
* `ShFEGUIPage.RevertSaveImages` (export 8208, stock 0xD1CE8) and `SetSaveButtonImage` (export 8209, stock 0xD2470) both assign the plain material to all five states of SHBTN5SaveStyle. Slots 1–5 use the _hili material for states 1 and 2. The hash-guarded private package builder restores that same suffix in both slot-six paths, increases each serialized/expanded function by 18 bytes, and relocates the affected forward VM destinations. New exports are appended to the private image; retail SHGame.u remains untouched.

## Verification

* Independent relocated export parse: sizes 1928→1946 and 2033→2051, _hili references 10→12 each; expanded bytecode lengths 2660/2781. Private image SHA-256 40780f7dbd6010aac50e324ba0ef2fbaaa770855630eabd2ea8915d3a7a26d33.
* In the actual Russian Book_FrontEnd, using a scratch Proton prefix and a runtime-only probe, all six GUIStyles.Images arrays had the native normal/hover/pressed/disabled state materials (6/6). Slot 6 empty used box_button / box_button_hili; occupied with matching scratch save metadata used 6_Hamlet / 6_Hamlet_hili. The native delete confirmation page was opened for slot 5, and the localized numbered text resolved correctly. The probe never confirmed deletion. Scratch save and metadata were restored; no live saves were touched.
* Full native regression suite: make test, test-layout, test-scale, test-close, NATIVE_SUITE_OK. Numbered Russian prompt tested for 1–6, a two-digit suffix, malformed inputs and English.
* Only Makefile, menu.hpp, language.hpp, check.cpp and check_scale.cpp changed relative to the prior FPS build. All prior FPS corrections retained. Non-instrumented candidate SHA-256 77ab292877a2bfcec95a5619612e8e8a6a10c4951634988e3c1ec3462c5f45c9.
* Installed in the regular game at 19:11 MSK; live ASI verified byte-for-byte against the candidate and prior binary backed up. Physical mouse/gamepad visual confirmation remains pending. No original package change.
