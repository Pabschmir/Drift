# Drift 0.11.5 · Widget architecture

## 1. Identity and routing

[WidgetCatalog.h](../source/WidgetCatalog.h) is the shared manifest. Each of its 58 entries has a stable dock URI, name, icon, colour, bar slot, Control Center kind, Settings page, description and dependency. All entries support all three placements. The stored URI and numeric slots stay independent of ordering and translated text. Static assertions cover duplicate URIs and IDs, retired slots, ranges and completeness. The manifest contains no Windows handles, provider objects or startup callbacks.

[WidgetActions.h](../source/WidgetActions.h) supplies the shared primary action and panel choice through `widgets::invoke`, cached status through `widgets::state` and the context destination through `widgets::manage`. These use the manifest's bar ID as a dispatch key. Widgets with a single action describe it when no live state is meaningful. Conditional availability is resolved by the existing provider when a user invokes it. Listing the catalog creates no provider, timer, permission prompt or recorder.

Specialized existing controls retain their own hit areas. Examples include the media player's buttons, volume and brightness sliders, the tray, weather and the Control Center output chooser. Smaller placements use a glyph, a short status or a chooser that leads to the same operation. The compact brightness and power actions open the appropriate Windows settings page. The Control Center tile for Control Center opens its editor. The existing OBS recorder remains distinct from Capture. A screenshot still uses the user's screenshot tool.

## 2. Placement and persistence

| Surface | Representation | Storage and migration |
| --- | --- | --- |
| Desktop bar | Existing native module or compact glyph in a left, center or right zone. Side bars use top and bottom. | Existing slots 0–38 keep their meanings. Slot 28 remains retired. Slots 39–58 default off. The reader extends old orders and clears absent slots on old display records. |
| Control Center | Native controls or resizable compact tiles with a glyph and, when wide enough, status. | Kinds 0–30 and retired 19 keep their meanings. New kinds 31–58 use the existing packed module, unique instance ID, pages and layout engine. |
| Main and mirrored docks | Existing special tile or dock icon. | The original nine URI mappings remain in order. New entries use the normal shortcut list and mixed shelf order. A mirror intentionally edits the main layout. |
| Independent dock | Same visual types as the main dock. | The profile keeps its own shortcuts, groups, order and icon overrides. |
| This display only | Running windows on the selected monitor plus explicitly pinned widgets. | A separate ordered LocalWidgets list belongs to that display. Empty on upgrade. Neither main pins nor independent layouts are imported. |

[WidgetLibrary.h](../source/WidgetLibrary.h) reads and edits these owners directly. A secondary dock temporarily exchanges active UI state with the main dock. The library enters the main scope before editing the selected profile. Placement changes never issue a stop command. A hidden dock can reuse its previous composition sprites, so Capture refreshes its icon on session and recording transitions. An empty or changing dock uses its midpoint as a fallback anchor.

Use Settings → Widgets or `>library`. Ctrl+F searches names and descriptions. The detail view shows compact previews, a primary action, the configuration destination, dependencies and placement choices. Tab and Shift+Tab traverse rows. Enter or Space activates a row. The current bar editor, Control Center gallery, dock menus and contextual links share these same layouts. The floating desktop editor stays under `>widgets`. The library is also reachable through `>widgets library`.

The existing primary and companion bar model remains. A disabled or linked companion must be enabled or unlinked before independent edits. The fixed island and collapsed top edge are specialized bar styles with limited space. They keep their built-in layout, with Capture activity available even when regular modules are collapsed. Use the standard desktop bar for arbitrary widget arrangements. Existing conditional modules such as battery, active media and unread badges can be hidden while empty. The dock supports 48 regular pins and each Control Center page holds 32 tile instances. For duplicate instances, the library edits the first matching instance on the selected page. The board editor addresses individual instances and locks.

## 3. Capture lifetime and consent

[Capture.h](../source/Capture.h) owns one session shared by the bar, board, dock, Settings and shortcuts. [CapturePanel.h](../source/CapturePanel.h) uses the native flyout and [CapturePipe.h](../source/CapturePipe.h) owns the worker's private process and pipes. The same host controls can operate both modes simultaneously. Selecting one mode starts a proposal without creating a helper. The live launch validates the display identity and bounds again. A close or cancel abandons the proposal. A microphone grant is specific to the current session and requires its own affirmative action. The preference to ask at sign-in defaults off and requires a Drift sign-in entry that uses `--startup`. Old master-enable values never start recording.

A positive frame count after encoder readiness enables Save clip. The host displays the retained video timestamp span rather than extrapolating from the configured duration. A clip can include extra time back to the preceding keyframe. Stopping replay drops retained references. Stopping both modes leaves no recorder once finalization completes. The flyout lists the last two confirmed files in memory. The folder persists between runs. A failed helper leaves the shell alive and requires a new user action.

The Rust worker, its [protocol](../capture/PROTOCOL.md), [upstream ledger](../capture/UPSTREAM.md) and [dependency inventory](../capture/notices/DEPENDENCIES.md) are independent from placement. No additional backend runs per widget.

## 4. Review order

1. Inspect Capture state, the flyout, shortcut defaults, and the helper's SPAN and ERROR events. See [the synthetic pipe test](../tests/ReviewIntegration.h).
2. Inspect the catalog, placement adapters and [four-display tests](../tests/WidgetReview.h).
3. Inspect the Settings and contextual entry points, then compare [native renders](Gallery.md) and the [earlier controls](images/capture-before-0.png) and [flyout](images/capture-before-6.png).
4. See [verification and known limits](Release-0.11.5.md) before testing. Keep the old profile backup for rollback. A 0.11.4 reader cannot interpret new Control Center kinds.
