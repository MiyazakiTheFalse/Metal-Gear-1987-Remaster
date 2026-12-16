"""Source contract gate; checks abstract reachability, not UE geometry or AI."""
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def load(name):
    return json.loads((ROOT/"data"/name).read_text(encoding="utf-8"))
def valid_service(s):
    return (not s&~1 or s&2) and (not s&16 or s&8) and (not s&32 or s&1) and (not s&128 or s&52) and (not s&64 or s&128)
def allows(rule,m,s,a,crew,u=0,roof=0,b2=0,late=0):
    return all((v & rule.get(k,0))==rule.get(k,0) for k,v in (("mission",m),("service",s),("annex",a),("upper",u),("roof",roof),("b2",b2),("late",late))) and (not rule.get("crew") or crew)
def reach(p,start,m,s,a,crew,u=0,roof=0,b2=0,late=0):
    seen={start}
    while True:
        expanded=seen|{e["to"] for e in p["edges"] if e["from"] in seen and any(allows(r,m,s,a,crew,u,roof,b2,late) for r in e["any"])}
        if expanded==seen:return seen
        seen=expanded
def validate():
    g=load("campaign_graph.json"); balance=load("campaign_balance.json"); p=load("current_portals.json")
    areas={a["id"] for a in load("area_contracts.json")["areas"]}
    stages={s["id"] for s in g["stages"]}
    assert [s["id"] for s in g["stages"]]==[s["stage"] for s in balance["stages"]]
    acquired=set(); completed=set()
    for stage,contract in zip(g["stages"],balance["stages"]):
        assert set(stage["requires"])<=completed,stage["id"]
        assert set(contract["entry_requirements"])<=acquired,stage["id"]
        assert stage["awards"]==contract["earned"],stage["id"]
        assert not set(contract["earned"])&set(contract["optional"]),stage["id"]
        acquired.update(contract["earned"]);completed.add(stage["id"])
    assert "escaped" in acquired
    assert all(e["from"] in stages and e["to"] in stages for e in g["connections"])
    assert len(p["rooms"])==len(set(p["rooms"])) and set(p["rooms"])<=areas
    assert len(p["edges"])==len({e["id"] for e in p["edges"]})
    # Only the roof and basement lift circuits are directional. All other portal links must still be symmetric.
    lifts={("b2.north_lift","b2.roof_loop"),("b2.south_lift","b2.north_lift"),
           ("b2.lower_lobby","b2.pump_hall"),("b2.pump_hall","b2.north_lift"),
           ("b2.lower_lobby","b2.second_floor"),("b2.second_floor","b2.north_lift")}
    assert {(e["from"],e["to"]) for e in p["edges"]
            if e["kind"]=="lift" and e["from"].startswith("b2.")}==lifts
    for e in p["edges"]:
        assert e["from"] in p["rooms"] and e["to"] in p["rooms"] and e["any"]
        if (e["from"],e["to"]) in lifts:
            assert not any((x["from"],x["to"])==(e["to"],e["from"]) for x in p["edges"])
            continue
        assert any(x["from"]==e["to"] and x["to"]==e["from"] and x["any"]==e["any"] for x in p["edges"]),e["id"]
    for r in load("backtracking_contracts.json")["routes"]:
        assert r["from"] in areas|stages and r["to"] in areas|stages,r["id"]
        assert all(r.get(k) for k in ("trigger","reward","change","signpost","return_path","tests")),r["id"]
    count=0
    for m in (3,7,15,31,63):
        for s in range(256):
            if not valid_service(s) or (s&2 and not m&16) or (m&32 and not s&128):continue
            for a in ((0,1,3,7,15,31,63) if m&32 else (0,)):
                for crew in (False,True):
                    if crew and not ((s&64 or s&3==3) and s&96):continue
                    for u in (range(32) if a==63 else (0,)):
                        if (u&8 and u&3!=3) or (u&16 and not u&8):continue
                        reached=reach(p,p["rooms"][0],m,s,a,crew,u)
                        if m&16:assert "tideworks.pumps" in reached
                        if s&52:assert "tideworks.quay" in reached
                        assert ("annex3.armoury" in reached)==bool(m&32)
                        for bit,room in ((1,"annex3.shoot_gunner"),(2,"annex3.card_store"),(4,"annex3.charge_store"),(16,"annex3.uniform_room"),(32,"annex3.service_landing")):
                            assert (room in reached)==bool(a&bit)
                        assert ("annex3.service_return" in reached)==bool(a&32)
                        for room in ("upper.utility","upper.service_loop","upper.social_post","annex3.kennel"):
                            assert (room in reached)==bool(a&32)
                        assert ("upper.barracks" in reached)==bool(a&32 and u&3==3)
                        assert ("upper.roof_store" in reached)==bool(a&32 and u&8)
                        assert ("upper.roof_deck" in reached)==bool(a&32 and u&8)
                        assert ("upper.roof_lookout" in reached)==bool(a&32 and u&8)
                        assert ("upper.detector_store" in reached)==bool(a&32 and u&8)
                        assert "court.landing" not in reached
                        for room in reached:assert p["rooms"][0] in reach(p,room,m,s,a,crew,u)
                        count+=1
    # New logical sector is reachable only after the explicit landing transaction.
    for u in range(64):
        if (u&8 and u&3!=3) or (u&16 and not u&8) or (u&32 and u&3!=3):continue
        for roof in range(16):
            if roof&14 and (not roof&2 or not u&16):continue
            reached=reach(p,"upper.roof_lookout",63,255,63,False,u,roof)
            for room in ("court.landing","court.card_corridor","court.card_store","desert.supply_road","desert.vehicle_post","b2.personnel_approach"):
                assert (room in reached)==bool(u&24==24 and roof&2)
            assert "b2.receiving" not in reached
            if u&24==24 and roof&2:
                admitted=reach(p,"upper.roof_lookout",63,255,63,False,u,roof,1)
                assert "b2.receiving" in admitted
                assert "upper.roof_lookout" in reach(p,"b2.receiving",63,255,63,False,u,roof,1)
            if "court.landing" in reached:assert "upper.roof_lookout" in reach(p,"court.landing",63,255,63,False,u,roof)
    # Admission permits both works paths. A held machine never gates the lift or card.
    works={"b2.drainage","b2.weighbridge","b2.north_lift","b2.roof_loop","b2.south_lift","b2.card5_store","b2.radio_recess"}
    lower={"b2.lower_lobby","b2.pump_hall","b2.records","b2.contact_room"}
    second={"b2.second_floor","b2.thermal_approach","b2.paired_security","desert2.survey","b3.flooded_service","b3.detention_trial","b3.tx55_survey","b3.escape_practice"}
    for flags in (0,1,3,7):
        def explore(graph,origin):
            return reach(graph,origin,63,255,63,False,24,10,flags)
        seen=explore(p,"b2.personnel_approach")
        assert (works & seen)==(works if flags&1 else set())
        assert (seen & lower)==(lower if flags&3==3 else set())
        assert (seen & second)==(second if flags==7 else set())
        if flags&1:
            for name in works | (lower if flags&3==3 else set()) | (second if flags==7 else set()):
                assert "b2.receiving" in explore(p,name)
            if flags&3==3:
                # Optional branches must never block travel.
                for optional in ("b2.radio_recess","b2.records","b2.contact_room"):
                    cut=dict(p,edges=[e for e in p["edges"] if optional not in (e["from"],e["to"])])
                    assert "b2.pump_hall" in explore(cut,"b2.receiving")
                    assert "b2.receiving" in explore(cut,"b2.pump_hall")
            if flags==7:
                cut=dict(p,edges=[e for e in p["edges"] if "b2.thermal_approach" not in (e["from"],e["to"])])
                assert "b2.second_floor" in explore(cut,"b2.receiving")
                assert "b2.receiving" in explore(cut,"b2.second_floor")
            # Removing either lift must break just that direction of the circuit.
            for origin,target in lifts:
                if flags!=7 and (origin in second or target in second):continue
                if flags&3!=3 and (origin in lower or target in lower):continue
                cut=dict(p,edges=[e for e in p["edges"] if (e["from"],e["to"])!=(origin,target)])
                assert target not in explore(cut,origin)
                assert origin in explore(cut,target)
            for direct in [True,False]:
                pair={"b2.drainage","b2.north_lift" if direct else "b2.weighbridge"}
                reduced=dict(p,edges=[e for e in p["edges"] if {e["from"],e["to"]}!=pair])
                assert "b2.card5_store" in explore(reduced,"b2.receiving")
                assert "b2.receiving" in explore(reduced,"b2.card5_store")
    # The optional service link is directly usable only after earned local release.
    link=[e for e in p["edges"] if e["id"].startswith("portal.service_link.")]
    assert len(link)==2
    for e in link:
        for flags in (0,1,3,7):
            for note in (0,1,2,6,14,16,22,30,31):
                usable=any(allows(r,63,255,63,False,24,6,flags,note) for r in e["any"])
                assert usable==(flags==7 and bool(note&16))
    # Compare graph reach after suppressing the pre-existing courtyard transfers.
    isolated=dict(p,edges=[e for e in p["edges"] if not e["id"].startswith("portal.court.landing.")])
    for start,end in (("upper.roof_store","b2.second_floor"),("b2.second_floor","upper.roof_store")):
        assert end not in reach(isolated,start,63,255,63,False,24,6,7,0)
        assert end in reach(isolated,start,63,255,63,False,24,6,7,22)
    return count
if __name__=="__main__":
    print(f"Campaign design gate passed: {validate()} legal coarse states; NOT engine-tested.")
