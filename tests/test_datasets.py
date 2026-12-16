import unittest
from alignbench.datasets import generate, oracle, CASES


class DatasetTests(unittest.TestCase):
    def test_partition_identity(self):
        for m in (3, 4, 5, 8):
            for n in (0, 1, 7, 64):
                for case in CASES:
                    with self.subTest(m=m, n=n, case=case):
                        s = generate(m, n, 3, case)
                        a = set(s[0])
                        for x in s[1:-1]:
                            a.intersection_update(x)
                        yes = oracle(s, "intersection")
                        no = oracle(s, "difference")
                        self.assertFalse(yes & no)
                        self.assertEqual(yes | no, a)
                        self.assertTrue(all(len(x) == len(set(x)) for x in s))

    def test_known_partial(self):
        s = generate(5, 64)
        self.assertEqual(len(oracle(s, "intersection")), 16)
        self.assertEqual(len(oracle(s, "difference")), 16)

    def test_reproducible(self):
        self.assertEqual(generate(4, 64, 11), generate(4, 64, 11))

    def test_invalid(self):
        for m, n in ((2, 1), (33, 1), (4, -1)):
            with self.assertRaises(ValueError):
                generate(m, n)
