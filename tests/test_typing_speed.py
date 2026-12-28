import ctypes
import subprocess
import tempfile
import unittest
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / 'modules/status-screen/src/typing_speed.c'
BARS = 17


class Speed(ctypes.Structure):
    _fields_ = [('wpm', ctypes.c_uint8), ('bars', ctypes.c_uint8 * BARS)]


class TypingSpeedTest(unittest.TestCase):
    def setUp(self):
        # A fresh copy each time: the module keeps its state in statics
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        lib = Path(tmp.name) / 'typing_speed.so'
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-shared', '-fPIC',
                        str(SRC), '-o', str(lib)], check=True)
        self.lib = ctypes.CDLL(str(lib))
        self.lib.typing_speed_tick.restype = ctypes.c_bool
        self.lib.typing_speed_get.restype = ctypes.POINTER(Speed)

    def tick(self, typed):
        active = self.lib.typing_speed_tick(typed)
        return self.lib.typing_speed_get().contents.wpm, active

    def test_steady_typing(self):
        # 5 characters a second is a word a second
        speeds = [self.tick(5)[0] for _ in range(30)]
        self.assertEqual(speeds[2:], [60] * 28)
        self.assertLessEqual(max(speeds), 60)

    def test_first_key_is_not_a_sprint(self):
        self.assertEqual(self.tick(1)[0], 4)

    def test_runs_down_and_stops(self):
        for _ in range(10):
            self.tick(5)
        results = [self.tick(0) for _ in range(60)]
        self.assertEqual(results[7][0], 0)
        self.assertTrue(results[7][1])
        self.assertFalse(results[-1][1])
        self.assertEqual(list(self.lib.typing_speed_get().contents.bars), [0] * BARS)

    def test_caps_at_a_byte(self):
        self.assertEqual(self.tick(5000)[0], 255)


if __name__ == '__main__':
    unittest.main()
