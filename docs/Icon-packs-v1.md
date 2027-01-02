# Drift icon packs, version 1

Choose Appearance → Type & icons → Active icon pack. Select System icons, macOS Icons, a remembered folder or Import local pack. Review the actual app samples before applying. Keep the folder in place. A plain folder of PNG or ICO files named after apps remains valid. A manifest takes precedence over folder scanning.

## Community format

Place UTF-8 JSON named `drift-icons.json` at the root of a local directory. Example with an asset at `art/browser.png` follows.

```json
{
  "version": 1,
  "name": "Paper",
  "author": "Example",
  "license": "CC0-1.0",
  "mappings": [
    {"application": "Google Chrome", "icon": "art/browser.png", "aliases": ["chrome.exe"]}
  ]
}
```

Use a name up to 64 characters and up to 512 mappings. Use a unique application name, executable stem or package ID per entry and at most 16 aliases per mapping. Resolution is case insensitive. The loader strips common launcher and image suffixes. Individual overrides win, then exact keys, then unambiguous aliases and built-in equivalents. Missing or undecodable artwork falls back to Windows. Use relative forward-slash paths, PNG or ICO, up to 4 MiB each. Traversal, links and unsupported versions are rejected. Optional author, license and other metadata are informational. Only include assets you may redistribute.

Right-click an app in the dock or Start and choose Edit icon. Choose a local file, keep Windows artwork, reset to the pack, or look for alternatives. Per-dock choices remain separate and take priority. System icons suspends the pack and its global overrides without removing saved choices.

## Online matching

After permission, the preview may search up to six app names. Applying the pack enables the rest. Local and system packs require no key. The [macOSicons API](https://macosicons.com/developers) requires authentication. Its [terms](https://macosicons.com/developers/terms) permit individual keys or a server proxy. Drift uses individual Windows Credential Manager entries. Do not ship a key, bundle provider assets, sell icons or mirror the catalog. Creator ownership and attribution must be retained. See Artwork credits. Cached artwork is usable for up to 30 days. A provider choice references a cached variant and may require reselection after expiry.

The local limit is 45 searches per rolling 30 days across matching, preview, manual searches and refresh. A new key verification uses a separate fixed search. No part of this format installs or edits Windows shortcuts.
