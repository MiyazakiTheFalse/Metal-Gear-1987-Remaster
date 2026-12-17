import tempfile
import unittest
from pathlib import Path
from trace_source_fidelity import (REFERENCE, card_locations, evaluate, validate_public,
                                  write_observations)

def sample():
    return {"jar_sha256": REFERENCE, "rooms": [
        {"group": 9, "slot": 4, "pickups":[{"type":56,"variant":6}],
         "actor_types":[75,75],"events":[{"script":24}],"radio":[{"base_message_id":260}],
         "contact_candidates":[],"exits":[{"group":9,"slot":5}]},
        {"group":9,"slot":5,"pickups":[],"actor_types":[],"events":[],
         "contact_candidates":[{"type":87,"index":20}],"radio":[],"exits":[]}]}

def case():
    return {"id":"SF-TEST","fix":["FIX-006"],"stage":"s12","rooms":[[9,4],[9,5]],
            "actors":[[9,4,75,2]],"scripts":[[9,4,24]],"radio":[[9,4,260]],
            "contacts":[[9,5,87,20]],"paths":[[[9,4],[9,5]]],"cards":[7,8],
            "checks":["observe award and reload"]}

class FidelityTests(unittest.TestCase):
    def test_public_cases(self):
        self.assertEqual(validate_public(),11)
    def test_candidates_not_proof(self):
        result=evaluate(sample(),[case()])
        found=result["cases"][0]
        self.assertEqual(found["static_result"],"matches_recorded_candidates")
        self.assertEqual(found["card_candidates"]["7"],[{"room":[9,4],"variant":6}])
        self.assertEqual(found["card_candidates"]["8"],[])
        self.assertFalse(found["canonical_binding_authorized"])
        self.assertEqual(found["playback_status"],"not_observed")
    def test_all_candidate_mismatches_and_unknown_digest(self):
        r=sample()
        r["rooms"][0].update(actor_types=[75],events=[],radio=[],exits=[])
        r["rooms"][1]["contact_candidates"]=[]
        self.assertEqual(len(evaluate(r,[case()])["cases"][0]["mismatches"]),5)
        r["jar_sha256"]="incorrect"
        with self.assertRaises(ValueError):
            evaluate(r,[case()])
    def test_unmapped_variant_and_noncard(self):
        r=sample()
        r["rooms"][0]["pickups"].extend([{"type":56,"variant":9},{"type":52,"variant":7}])
        result=card_locations(r)
        self.assertEqual(result["unmapped_variants"],[{"room":[9,4],"variant":9}])
        self.assertEqual(result["static_pickups"]["8"],[])
    def test_never_overwrite_observations(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/"playback.csv"
            write_observations(p,[case()])
            first=p.read_bytes()
            with self.assertRaises(FileExistsError):
                write_observations(p,[case()])
            self.assertEqual(p.read_bytes(),first)

if __name__=="__main__":
    unittest.main()
