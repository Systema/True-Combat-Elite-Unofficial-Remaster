import hashlib
import importlib.util
from pathlib import Path
import struct
import unittest
import wave


ROOT = Path(__file__).resolve().parents[2]
SOUNDS = {
    "tceWallSlamSounds[TCE_SLAM_MAT_DEFAULT]": "slam/slam_default.wav",
    "tceWallSlamSounds[TCE_SLAM_MAT_STONE]": "slam/slam_stone.wav",
    "tceWallSlamSounds[TCE_SLAM_MAT_METAL]": "slam/slam_metal.wav",
    "tceWallSlamSounds[TCE_SLAM_MAT_TIN]": "slam/slam_tin.wav",
    "tceWallSlamSounds[TCE_SLAM_MAT_WOOD]": "slam/slam_wood.wav",
    "tceWallSlamSounds[TCE_SLAM_MAT_GLASS]": "slam/slam_glass.wav",
    "tceCoverBumpSounds[0]": "slam/cover_bump1.wav",
    "tceCoverBumpSounds[1]": "slam/cover_bump2.wav",
}
SOUNDS.update({
    f"tceDiveLandSounds[{i}]": f"foley/dive_land{i + 1}.wav"
    for i in range(4)
})


class SlamAudioAssetsTest(unittest.TestCase):
    def test_registered_sounds_are_playable_and_packaged(self):
        source = (ROOT / "src/cgame/cg_main.c").read_text(encoding="utf-8")
        spec = importlib.util.spec_from_file_location(
            "resource_assets", ROOT / "tools/release/resource_assets.py"
        )
        resources = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(resources)
        inventory = resources.resource_paths("game", ROOT)
        digests = set()
        for field, name in SOUNDS.items():
            path = "sound/player/" + name
            with self.subTest(path=path):
                self.assertIn(
                    f'cgs.media.{field} = trap_S_RegisterSound("{path}", qfalse);',
                    source,
                )
                self.assertIn(path, inventory)
                self.assertEqual(inventory[path], ROOT / "pak" / path)
                digests.add(hashlib.sha256(inventory[path].read_bytes()).digest())
                with wave.open(str(inventory[path]), "rb") as sound:
                    self.assertEqual(sound.getcomptype(), "NONE")
                    self.assertEqual((sound.getnchannels(), sound.getsampwidth()), (1, 2))
                    self.assertEqual(sound.getframerate(), 22050)
                    self.assertGreater(sound.getnframes(), 2205)
                    samples = sound.readframes(sound.getnframes())
                    self.assertEqual(len(samples), sound.getnframes() * 2)
                    peak = max(abs(value[0]) for value in struct.iter_unpack("<h", samples))
                    self.assertGreater(peak, 1000)
        self.assertEqual(len(digests), len(SOUNDS))


if __name__ == "__main__":
    unittest.main()
