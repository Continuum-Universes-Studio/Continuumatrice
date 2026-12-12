# Card art variants (client contract)

The art visibility selector in the main window is saved locally in
`cards_display.ini`. Its default is **Streamer**. It affects card pictures in
the deck editor, database view, game board and replay; it is not a match rule.

Each card printing can have up to four rendered card images. Store the files
under the configured `pics/CUSTOM` directory (subdirectories are indexed):

| Tier | Local filename for a card named `Sapphire Guardian-f` | XML `<set>` attribute |
| --- | --- | --- |
| Canonical | `Sapphire Guardian-f--canonical.png` | `picurlCanonical` |
| Unveiled | `Sapphire Guardian-f--unveiled.png` | `picurlUnveiled` |
| Lewd | `Sapphire Guardian-f--lewd.png` | `picurlLewd` |
| Streamer | `Sapphire Guardian-f--streamer.png` | `picurlStreamer` |

JPEG images work as well. The unsuffixed legacy filename and `picurl` count as
Canonical for loading existing card data. A dedicated variant takes precedence.
The exporter should write each available rendered image with its tier suffix;
missing tiers must be omitted. XML attributes are optional absolute image URLs.
For an export installed in `pics/CUSTOM`, no URL attributes are needed.

| Preference | Lookup order |
| --- | --- |
| Streamer | Streamer only; show the missing-art state if absent |
| Canonical | Canonical, Streamer, then legacy unsuffixed art |
| Mature | Lewd, Unveiled, Canonical, Streamer, then legacy unsuffixed art |

Generic picture providers have no art tier metadata and are not consulted for
these preferences. An image requested under an earlier preference cannot fill
the cache entry for the current preference. This keeps a late image download
from changing what appears after switching to Streamer. A card with only a
Streamer rendering remains visible in Canonical and Mature modes: Streamer
art also serves as its canonical presentation.

The MSE export template still needs corresponding optional image slots and a
render loop for each populated tier. This document defines the filenames and
XML attribute names for that implementation.
