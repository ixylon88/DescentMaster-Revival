"""Independent, synthetic model of the laser-level GUI round-trip.

No original binary, decompiled source, or user save files are required.
This describes the behavior observed in the private VB3 reconstruction,
not a claim that the modern editor should implement the same bug.
"""
import unittest


LABELS = ("1 - Laser 1", "2 - Laser 2", "3 - Laser 3", "4 - Laser 4")


def list_index_for_stored_level(stored_level, labels=LABELS):
    """Model how a VB3 list selects an entry whose label is level+1."""
    needle = stored_level + 1
    found = None
    for index, label in enumerate(labels):
        # VB Val() applied to strings beginning with a decimal prefix.
        prefix = label.split(" ", 1)[0]
        if int(prefix) == needle:
            found = index
    return found


def saved_level_from_list_index(game_variant, list_index):
    """Model the game's differing save conversions (0/1 D1; 2/3 D2)."""
    return list_index + 1 if game_variant < 2 else list_index


class LaserLevelRoundTripTests(unittest.TestCase):
    def test_game_variant_names_are_not_needed_for_numeric_rule(self):
        self.assertEqual(list_index_for_stored_level(0), 0)
        self.assertEqual(list_index_for_stored_level(1), 1)
        self.assertEqual(list_index_for_stored_level(2), 2)

    def test_descent_i_roundtrip_increments_without_user_edit(self):
        for variant in (0, 1):
            for stored_level in (0, 1, 2):
                selected = list_index_for_stored_level(stored_level)
                self.assertEqual(saved_level_from_list_index(variant, selected), stored_level + 1)

    def test_descent_ii_roundtrip_preserves_value_without_user_edit(self):
        for variant in (2, 3):
            for stored_level in (0, 1, 2):
                selected = list_index_for_stored_level(stored_level)
                self.assertEqual(saved_level_from_list_index(variant, selected), stored_level)

    def test_missing_list_entry_remains_unresolved(self):
        self.assertIsNone(list_index_for_stored_level(4))


if __name__ == "__main__":
    unittest.main()
