"""Source and fit checks for the two wall-mounted annex cameras."""
import math
from pathlib import Path
import struct
import tempfile
import unittest
import wave

from author_camera_meshes import build
from content_catalog import ROOT, audio_names, load, plan
from generate_surveillance_audio import build as generate

SRC = ROOT/'unreal/MGRemaster/Source/MGRemaster/Private'


class CameraAssets(unittest.TestCase):
    def test_wall_seating_and_moving_clearance(self):
        def points(name):
            path = ROOT/'assets/production_meshes'/('camera_'+name+'_v1.obj')
            return [tuple(map(float,row.split()[1:])) for row in path.read_text().splitlines()
                    if row.startswith('v ')]

        # The authored wall face is 22 cm behind each pivot. Only the fixed
        # plate seats into it. The pitched hood must clear it even obliquely.
        bracket = points('mount')
        self.assertAlmostEqual(min(x for x,y,z in bracket)-6.5, -22.5)
        self.assertAlmostEqual(min(z for x,y,z in bracket)+15.125, .25)
        angle=math.radians(17)
        c,s=math.cos(angle),math.sin(angle)
        for name,dx,dz in [('hood',0,0),('optic',19.25,.7)]:
            vertices=[((x+dx)*c+(z+dz)*s,y) for x,y,z in points(name)]
            for yaw in range(-91,92):
                a=math.radians(yaw)
                gap=min(22+x*math.cos(a)-y*math.sin(a) for x,y in vertices)
                self.assertGreater(gap,.5,(name,yaw,gap))

    def test_no_partial_install_and_same_query_owners(self):
        code=(SRC/'MGSecurityCamera.cpp').read_text()
        for name in build():
            self.assertIn(f'"/Game/Foundry/{name}.{name}"',code)
        self.assertEqual(code.count('MGFoundry::ValidHousing('),3)
        self.assertIn('if(Black&&Enamel&&Glass)',code)
        self.assertLess(code.index('Part(Pan,Barrel'),code.index('Body->SetVisibility(false,false)'))
        self.assertIn('if(!bFitted)',code)
        self.assertIn('Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision)',code)
        self.assertIn('Piece->SetCanEverAffectNavigation(false)',code)
        self.assertIn('M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block)',code)
        self.assertIn('Head->SetupAttachment(Pan)',code)
        self.assertIn('Lens->SetupAttachment(Head)',code)
        self.assertIn('Direction()const{return Pan->GetForwardVector();}',code)
        self.assertIn('Cycle.Time=Surveillance::Cameras[PlacementIndex].Phase',code)
        self.assertIn('State.Step(Dt,Candidate&&Clear,Tracking,Scan)',code)
        self.assertIn('Disrupt(Surveillance::PulseTime)&&WasActive',code)
        self.assertIn('return Disrupt(Surveillance::JamTime)',code)
        self.assertIn('Surveillance::FieldReach(', (SRC/'MGPrototypeHUD.cpp').read_text())
        tick=code.split('void AMGSecurityCamera::Tick(',1)[1]
        self.assertNotIn('LoadObject<',tick)
        self.assertNotIn('NewObject<',tick)
        self.assertIn('Audible&&Clear&&!IsDisabled()&&Threat()==0',tick)

    def test_servo_audio_and_closure(self):
        names=set(audio_names(plan(load(),['surveillance_audio'])))
        self.assertEqual(names,{'camera_warn','camera_alarm','camera_jam','camera_servo'})
        with tempfile.TemporaryDirectory() as folder:
            generate(['camera_servo'],folder)
            with wave.open(str(Path(folder)/'camera_servo.wav'),'rb') as f:
                self.assertEqual((f.getframerate(),f.getnchannels(),f.getsampwidth()),(48000,1,2))
                count=f.getnframes()
                samples=struct.unpack(f'<{count}h',f.readframes(count))
            self.assertEqual(count,12720)
            self.assertEqual(max(map(abs,samples)),24500)
            self.assertLessEqual(max(abs(samples[0]),abs(samples[-1])),1)
