"""Algebraic regression for the manuscript leak (not a security proof)."""

import unittest


class PrivacyRegression(unittest.TestCase):
    def test_raw_sender_shares_reveal_predicates(self):
        # Two worlds: same final AND=false, different intermediate membership.
        a_sender, b_sender = 0x35, 0x79
        worlds = [(a_sender, b_sender ^ 1), (a_sender ^ 1, b_sender)]
        intermediate = [(u ^ a_sender == 0, v ^ b_sender == 0) for u, v in worlds]
        self.assertEqual(intermediate, [(True, False), (False, True)])
        self.assertEqual([a and b for a, b in intermediate], [False, False])

    def test_combined_zero_has_cancellation_error(self):
        # Over an 8-element additive group, two independent false residuals
        # cancel with probability 1/8. The implementation uses 128-bit GF.
        pairs = [(a, b) for a in range(8) for b in range(8)]
        self.assertEqual(sum(a ^ b == 0 for a, b in pairs), 8)

    def test_precomputed_rot_correction_truth_table(self):
        for e0 in (0, 1):
            for e1 in (0, 1):
                for c in (0, 1):
                    d = c ^ e1
                    self.assertEqual((e0 ^ d) == c, (e0 ^ e1) == 0)

    def test_rot_choice_correction_is_uniform(self):
        for e1 in (0, 1):
            self.assertEqual(sorted(c ^ e1 for c in (0, 1)), [0, 1])
