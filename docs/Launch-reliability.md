# Application launch reliability

## What failed in 0.11.3

Start discarded every AppsFolder result whose title also occurred in Programs. Unified search then kept only the first entry with each title. The shortcut list was per-user first, then shared. Sorting and stale history could leave a single obsolete shortcut visible. The click path at Start.h line 676 called ShellExecuteEx once on a cached item identifier and reported one generic message. It did not check the current target, refresh it, or try another proven representation. A successful desktop shortcut therefore said little about which object Drift invoked.

The report concerned Steam. The original failing HRESULT was unavailable. Tests reproduced the selection defect and simulated a Shell failure. They did not reproduce a live Steam failure. The resolver uses the same rules for all apps.

## Coverage and rules

| Surface | Discovery and action |
| --- | --- |
| Start and @ search | Enumerate AppsFolder and both Programs trees independently. Also read only direct executable shortcuts from the user and public desktop roots. Do not traverse desktop subfolders or index their documents. Refresh while Start is open and on reopening after 30 seconds. F5 refreshes search. A failed activation invalidates the catalog. |
| Pinned Start and folders | Preserve the saved target, parent, category and label. Open from the target even if icon loading has not produced a PIDL. The original Shell object remains available for virtual entries. |
| Main, mirrored, local and independent docks | Leave window focus, minimize and per-display membership to the production dock. Cold application launches from these surfaces and dock folders use the same resolver. Keep the original path as the arrangement, alias and artwork key. |
| Recents and suggestions | Check the original Windows recent link against its recorded destination and open application links intact. A changed link requires a refresh. Non-app documents retain Explorer reveal. Browser history continues to open in the browser. |
| Built-in destinations and notifications | Ordinary application targets enter the shared path. System commands with explicit arguments, document verbs, jump-list tasks, window activation, URLs and file drops retain their separate semantics. Removed the notification fallback that selected an open window by a substring of its name. |
| Defaults and upgrades | Fresh defaults resolve the Windows directory, exact registered App Paths in user/machine and both registry views, or supported package IDs on the destination PC. Missing entries are omitted. Existing layouts are never replaced. No preset, Start-pages.ini or developer profile is packaged. Explicit user exports are personal backups and can still contain local paths. |

The resolver uses the full target, argument string, working directory, show mode and available app identity. Different launches can have the same label. Distinct argument-bearing shortcuts and desktop versus Store registrations remain separate. Equivalent commands retain alternate paths in the index even when search displays one row. Broken local EXE targets are excluded. A valid same-title app is independently searchable. Its title is never proof that it can repair a pin.

For a shortcut the primary attempt is the actual .lnk file through Windows. Further attempts can use a freshly parsed item, a revalidated equivalent link, a registered Shell item or the exact executable with the original arguments, working directory and show mode for a simple link. Special RunAs, advertised and shimmed links stay with Windows. Terminal failures including cancellation, permission denial and policy refusal stop retries. Package activation uses the exact application ID and Windows Shell. The launcher does not start Explorer just to infer success.

The local LaunchBindings section associates the original pin with a unique registered desktop identity for uncomplicated commands. Moved or updated binaries can be recovered through that identity. For changed link targets, an explicit matching app ID, confirmed current registration and compatible command are required. Never use filename similarity, a display-name match, a guessed installation directory or the newest version folder. A previously missing legacy pin without sufficient identity may need manual repair. Choose Locate replacement, select the same file type, verify and confirm. The new choice applies on the next launch. This leaves custom icon keys and slot ordering intact. Bindings stay out of presets.

## Diagnostics and tests

The bounded local %LOCALAPPDATA%\\Drift\\Startup.log records elapsed time, a static launch type, a resolution method, outcome and numeric Windows error. Methods include file, parse, activate, desktop, equivalent, command, repair and original. No personal target, arguments, label or working directory is logged. Refresh Start apps, Show installed apps and explicit local repair are available after applicable failures.

- Run [tools/Check-Launch.ps1](../tools/Check-Launch.ps1) with the compiler toolchain path. A disposable native program verifies real .lnk, desktop fallback and exact-command launches with quoted parameters and a separate working directory. The suite also tests a vanished Start link, an obsolete same-name target, modified arguments, different directories, cancellation, policy refusal, denial, ambiguous bindings, simulated registration across version and drive changes, Store identity and persisted recovery.
- Run tools/Test-Review.ps1 -Cases launch. The hidden host examines the named local apps and exercises route selection with simulated failures. It seeds two synthetic default layouts with different drive letters and user names, omits missing apps and checks ordering. Run the upgrade and multidock checks alongside it.
- The developer checks do not open real Steam, Epic Games Launcher, Discord, Spotify, WhatsApp, ChatGPT, Microsoft Edge, Zen, Explorer, Calculator or Notepad. Local registration, fresh parsing and simulated activation are distinct from verifying each vendor's runtime startup. Use the personal testing guide to complete that step.

The tests cover recovery where evidence exists. A shortcut replaced with a new command is re-read, and ambiguous cases require the user's choice. Some Shell launches report success even when the target process subsequently fails. Drift cannot infer that failure from ShellExecuteEx alone.

## Reproduction with a working desktop shortcut

The [fixture](../tests/launch.cpp) compiles the production enumerator and catalog merge from Start.h. It redirects the four known-folder lookups to disposable directories and simulates an unavailable AppsFolder. All five stages passed for each of the eleven app names. The real Windows shortcuts in these tests point only to the fixture or a deliberately absent executable.

| Catalog inputs | Observed search result |
| --- | --- |
| Missing old target under user Programs, corrupt shared link, working public desktop link | One usable desktop result with the original arguments and working directory |
| Repaired shared link and a second equivalent user desktop link | One visible result with all three valid representations retained |
| Replaced user Programs shortcut with a different argument string | Two launch modes remained visible |
| Removed shared Programs and user desktop copies, then re-enumerated | Two valid modes remained, including the public desktop shortcut |
| Removed the last two app shortcuts | No stale entries, desktop documents or nested desktop shortcuts |

The [host inventory check](../tests/LaunchReview.h) simulates failed activation attempts until a validated desktop shortcut or an exact command is reached. A zero in the desktop column means that the test found no matching desktop alternative. Package-only entries normally use their registered app ID. Inventory depends on the local installation.
