# Control Center in Drift 0.10.3

Open Control Center from the sliders on the bar. Drag anywhere on a volume or brightness capsule. Its icon and percentage change contrast where the fill crosses them. The speaker in the header controls mute. If brightness control is unavailable, the brightness tile opens Windows display settings.

![Drift editor with a vertical volume control, gallery and placement preview](images/editor.png)

## Edit in place

1. Select **+**, right-click a gap or hold the left mouse button on empty space for 450 ms.
2. Drag a control to an empty position or over another control. The grid reserves locked positions first. Pull the curved lower-right handle to resize. The available sizes depend on the control.
3. Click a control in edit mode to lock it or reset its size. For sliders, choose a horizontal width of two, three or four columns or a vertical layout. Percentage visibility is separate for each instance.
4. Select **+** again to open the gallery. Type to filter its categories and controls. Click to insert or drag directly onto the page. Add more than one copy to use different sizes on different pages. Copies of a system control operate the same device.
5. Use **−** to remove a control. **Ctrl+Z** and **Ctrl+Y** traverse up to 32 edits. Escape cancels the active drag, closes the gallery or discards the editing session. Choose **Done** to keep the layout.

## Pages and profiles

Open **…** while editing to create, name, reorder or delete pages, select one of eight page symbols, reset the layout or switch profiles. Changing profiles saves the current layout. Everyday, Work and Play each support eight pages with 32 controls per page.

Drop a control on another page by dragging across its indicator, then moving to the destination cell before release. Select the page icon, use the left and right arrows or Page Up and Page Down, or scroll past the end of a page to navigate. Scroll over tall pages to reach more controls.

## Storage and recovery

Drift stores the layouts in the ControlCenter section of Drift.ini under Board0 through Board2. Existing tile order and sizes seed the first layout. The original settings remain available. The [Rust layout notes](Rust-layout.md) describe the record format, collision policy and test commands.

Settings opens in a separate window. The pin keeps it above other windows. Right-click a slider to restore its default. Undo and redo in Settings apply to sliders. The page, scroll offsets, search text and window bounds are saved on close.

Native glass requires no Windows Graphics Capture session. Optional optical glass uses a separate Windows session only when the necessary borderless permission is available. If access fails Drift falls back to native rendering.
