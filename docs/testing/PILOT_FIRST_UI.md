# Pilot-first navigation manual smoke tests

This checklist covers the UI-only change in PR #23. Existing editable fields,
write/verification logic and OS-specific APIs are unchanged.

## Initial view
- [ ] Start with Pilots / savegames selected.
- [ ] Other tabs read Game / ship and Weapons / items; the Game / ship panel reads Game / ship settings.
- [ ] Pilot/slot **headings and lists**, Open selected save, Save and Restore backup are visibly disabled when no save or folder is selected.
- [ ] No game folder or individual save path is shown.

## Folder selection
- [ ] Open game directory... appears at the upper left of the pilot page.
- [ ] A selected valid folder appears below its button and in the footer.
- [ ] Pilot/slot lists become enabled only after folder selection.
- [ ] A directory-only selection clears the previously opened save path.
- [ ] Canceling a folder dialog preserves the existing selection.
- [ ] Declining the unsaved-edits warning preserves the loaded save.

## Individual file
- [ ] Open individual save... appears top right on the same button row.
- [ ] Loading a save without a folder displays the full file path and does not enable pilot/slot lists.
- [ ] Opening a valid individual save **after selecting a game directory**
  clears the former game directory, pilot selection and slot list, including
  when the file is within the former folder; these are independent modes.
- [ ] The pilot/slot headings and list controls become visibly grey again.
- [ ] Cancelling an individual-file dialog or declining unsaved-edit
  confirmation preserves the folder and pilot selection.
- [ ] Opening an invalid individual save does not silently assert that it
  belongs to the selected pilot.
- [ ] Canceling individual file selection leaves the previous state unchanged.

## Layout, actions and compatibility
- [ ] At 100%, 125%, 150% and 200% DPI, labels and controls do not collide.
- [ ] Multiline path fields wrap or scroll and allow copying the full value.
- [ ] Footer path fields scroll horizontally rather than overlap the status.
- [ ] Editing a supported field enables Save beside Open selected save.
- [ ] Save retains its verified UTC backup and resets dirty state.
- [ ] Restore backup... appears beneath the pilot list, in place of the redundant
  selected-pilot caption; it is **disabled until a supported save is opened**.
- [ ] The Save edited copy... button is absent from Game / ship; ordinary
  Save still writes a verified staging file and UTC backup.
- [ ] After opening an individual save with no game directory, Restore backup
  remains available while pilot/slot selection stays disabled.
- [ ] Restoring a backup preserves the previous current slot under a new
  UTC suffix and never mutates the selected historical backup.
- [ ] Laser is mandatory; the **currently selected primary** is disabled
  for deselection regardless of whether it is Vulcan, Fusion, or another
  primary. The selected row shows `(primary weapon)` where it fits,
  `(primary)` as the preferred compact label, or `(P)` for very long names.
- [ ] Switch between saves whose selected primary weapon is Vulcan,
  Fusion, Plasma or another slot. The annotation follows the selected
  weapon, while every other optional checkbox remains editable.
- [ ] Long selected weapon names use the compact label when needed;
  no label text overlaps a checkbox or ammunition value.
- [ ] In the later ammunition PR #25, Vulcan/Gauss ammunition and D1/D2
  missile ammunition become editable. Test their 0..65535 input limits
  with the separate AMMUNITION_FIRST_WRITE.md checklist.
- [ ] Window title shows the **compiled target profile** `[9x/NT4]`,
  `[W2K]`, or `[XP]` without removing the PR/commit label. On modern
  builds it shows `[Win10/11]`; the marker must not change depending
  on the host OS used to run the same binary.

Actual Windows 95/98/ME and NT4 compatibility requires runtime testing.
