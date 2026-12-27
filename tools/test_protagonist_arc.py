import copy
import json
import unittest

from validate_protagonist_arc import CAMPAIGN, DATA, VIEW, render, validate


class CharacterGrowthReview(unittest.TestCase):
    def setUp(self):
        self.arc = json.loads(DATA.read_text(encoding="utf-8"))
        self.campaign = json.loads(CAMPAIGN.read_text(encoding="utf-8"))

    def test_review_covers_campaign_and_generated_document(self):
        validate(self.arc, self.campaign)
        self.assertEqual(VIEW.read_text(encoding="utf-8"), render(self.arc))

    def test_missing_stage_rejected(self):
        bad = copy.deepcopy(self.arc)
        bad["stages"].pop()
        with self.assertRaisesRegex(ValueError, "exactly one review"):
            validate(bad, self.campaign)

    def test_unverified_binding_rejected(self):
        bad = copy.deepcopy(self.arc)
        bad["stages"][0]["event_binding"] = "unverified.event"
        with self.assertRaisesRegex(ValueError, "unverified runtime claim"):
            validate(bad, self.campaign)

    def test_support_moment_cannot_add_dialogue(self):
        bad = copy.deepcopy(self.arc)
        row = next(r for r in bad["stages"] if r["kind"] == "support")
        row["sample_line"] = "This is additional dialogue."
        with self.assertRaisesRegex(ValueError, "supporting moment"):
            validate(bad, self.campaign)

    def test_phase_order_cannot_skip_or_repeat_stages(self):
        bad = copy.deepcopy(self.arc)
        bad["phase_order"][0]["range"].append("s03")
        with self.assertRaisesRegex(ValueError, "one ordered phase"):
            validate(bad, self.campaign)

    def test_all_phases_have_an_observable_primary(self):
        bad = copy.deepcopy(self.arc)
        for row in bad["stages"]:
            if row["phase"] == "spark":
                row["kind"] = "support"
        with self.assertRaisesRegex(ValueError, "lacks a primary review"):
            validate(bad, self.campaign)


if __name__ == "__main__":
    unittest.main()
