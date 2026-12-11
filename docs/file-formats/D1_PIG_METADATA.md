# DOS Descent I Registered PIG metadata

Refs #54. Standalone bounded reader, not yet part of the save validator or editor. The scope is the packed DOS Registered layout of the known 1.5 reference PIG, also present byte-identically in the supplied 1.4, 1.4a and Anniversary installations (SHA-256 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe; 4,920,305 bytes). Registered 1.0, Saturn and Shareware have different PIGs and are not covered by this evidence. A successful metadata read is not proof of edition identity.

Source: [BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C) and [PIGGY.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/PIGGY.C), with the corresponding record declarations in BM.H, VCLIP.H, EFFECTS.H, WALL.H, ROBOT.H, WEAPON.H, POWERUP.H and POLYOBJ.H.

| Count field offset | Table | Capacity | Packed record bytes | Reference count |
|---:|---|---:|---:|---:|
| 4 | Textures and tmap info | 800 | 2 + 28 | 584 |
| 22908 | Vclips | 70 | 82 | 0 (53 defined slots) |
| 28652 | Effects | 60 | 130 | 55 |
| 36456 | Wall clips | 30 | 66 | 26 (24 defined slots) |
| 38440 | Robots | 30 | 486 | 24 |
| 53024 | Robot joints | 600 | 8 | 500 |
| 57828 | Weapons | 30 | 115 | 30 |
| 61282 | Powerups | 29 | 16 | 28 |
| 61750 | Polygon models | 85 maximum | 734 + separate variable payload | 78 |

Two 250-byte sound tables follow the texture tables. Model descriptors and payloads end at 516550 in the reference. The remaining fixed tables and bitmap translation occupy 6640 bytes, matching the independently read PIG directory offset 523190. The directory starts with 1555 bitmap and 98 sound entries (17 and 20 bytes per directory record, respectively).

The animation arrays are sparse: the vclip count is zero in the real file despite 53 entries having a frame count of 1..30. Undefined entries have -1. Likewise, 24 wall clips have a positive frame count (1..20) with holes below the declared count of 26. Do not treat the count as a dense ID bound. Weapon homing flags at packed offset 19 are set for IDs 15, 18, 19, 21, 28, 29.

The reader uses explicit little-endian widths, checked counts and seeks within the metadata boundary; it returns resource counts, frame counts and homing flags. It checks model descriptor counts and aggregate model payload lengths and bounds the bitmap/sound directory. It deliberately does not decode the model payloads, validate all skipped metadata, individual bitmap/sound offsets or verify all resource relationships. Game/edition recognition, full resource validity and save-side checks remain separate. No writes or production integration.

Local strict GCC C89 (-pedantic -Wall -Wextra -Werror) with ASan and UBSan: 30 synthetic checks, zero failures, and successful read of the real v1.5 PIG. Exact tested Git blob hashes: C source 5150cce49525920b1dc95d1393f88a7e5a8978b8, header 641904c5719167e8053331be71a7f26b4462a8ca, test b88008f447baab2fcfaaea6ca4d3a5fbdb36f785. Reproduce using the test executable with no arguments for synthetic checks or with the path to the private PIG for metadata output. No copyrighted assets are committed.
