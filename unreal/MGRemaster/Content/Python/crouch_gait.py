"""Generic in-place two-bone gait adaptation of an existing crouch pose.

No engine dependency: parent-local position/quaternion pairs use (x,y,z,w)
rotations. The input is an existing rig pose, not a new character asset.
Lengths remain in the source coordinate units (UE centimetres in the adapter).
"""
import math


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(a, scalar):
    return tuple(x * scalar for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def length(a):
    return math.sqrt(dot(a, a))


def unit(a):
    n = length(a)
    if n < 1e-8:
        raise ValueError("Degenerate rig direction")
    return mul(a, 1.0 / n)


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def project_plane(v, normal):
    return sub(v, mul(normal, dot(v, normal)))


def qmul(a, b):
    v = add(add(mul(a[:3], b[3]), mul(b[:3], a[3])), cross(a[:3], b[:3]))
    return (*v, a[3]*b[3]-dot(a[:3], b[:3]))


def inverse(q):
    return (*mul(q[:3], -1), q[3])


def rotate(q, v):
    return qmul(qmul(q, (*v, 0)), inverse(q))[:3]


def align(a, b):
    """Shortest rotation taking direction a to b."""
    a, b = unit(a), unit(b)
    cosine = max(-1.0, min(1.0, dot(a, b)))
    if cosine < -0.999999:
        axis = unit(cross(a, (1, 0, 0) if abs(a[0]) < .8 else (0, 1, 0)))
        return (*axis, 0)
    return unit((*cross(a, b), 1 + cosine))


def compose(parent, local):
    p, r = parent
    t, q = local
    return add(p, rotate(r, t)), unit(qmul(r, q))


LEGS = tuple((f"thigh_{side}", f"shin_{side}", f"foot_{side}") for side in ("L", "R"))
BONES = ("pelvis", *LEGS[0], *LEGS[1])


class CrouchGait:
    """Adapt a fixed crouch pose while keeping ankle height in stance.

    Use the direction of the standing-to-crouch pelvis displacement as up,
    and the average forward knee bend as the sagittal forward direction.
    That keeps this independent of the source's Y-up / Unreal's Z-up basis.
    """
    def __init__(self, crouch, standing):
        self.pose = crouch
        self.up = unit(sub(standing["pelvis"][0], crouch["pelvis"][0]))
        self.legs = []
        forward = (0, 0, 0)
        for names in LEGS:
            thigh, shin, foot = names
            hip = compose(crouch["pelvis"], crouch[thigh])
            knee = compose(hip, crouch[shin])
            ankle = compose(knee, crouch[foot])
            forward = add(forward, project_plane(sub(knee[0], hip[0]), self.up))
            self.legs.append((names, hip, knee, ankle))
        self.forward = unit(forward)
        leg_length = min(length(sub(k[0], h[0])) + length(sub(a[0], k[0]))
                         for _, h, k, a in self.legs)
        self.half_stride = .32 * leg_length
        self.clearance = .085 * leg_length
        # Ensure both stance endpoints are reachable; shorten the stride
        # symmetrically rather than allowing IK to pull feet off the floor.
        for _ in range(16):
            if all(self._reachable(h, k, a, self._target(a[0], p))
                   for _, h, k, a in self.legs
                   for p in (0., .25, .5, .625, .75, .875)):
                break
            self.half_stride *= .85
        else:
            raise ValueError("Crouch pose cannot support a grounded stride")
        if self.half_stride < .12 * leg_length:
            raise ValueError("Reachable crouch stride is too short")
        self.travel_per_cycle = 4 * self.half_stride

    def _target(self, ankle, phase):
        phase %= 1.0
        if phase < .5:
            along = 1 - 4 * phase
            lift = 0.
        else:
            t = (phase - .5) * 2
            along = -1 + 2 * (t*t*(3-2*t))
            lift = self.clearance * math.sin(math.pi*t)**2
        return add(add(ankle, mul(self.forward, self.half_stride * along)), mul(self.up, lift))

    @staticmethod
    def _reachable(hip, knee, ankle, target):
        a, b = length(sub(knee[0], hip[0])), length(sub(ankle[0], knee[0]))
        d = length(sub(target, hip[0]))
        return abs(a-b) + 1e-5 < d < (a+b)*.985

    def frame(self, phase):
        result = {"pelvis": self.pose["pelvis"][1]}
        for i, (names, hip, knee, ankle) in enumerate(self.legs):
            target = self._target(ankle[0], phase + i*.5)
            a, b = length(sub(knee[0], hip[0])), length(sub(ankle[0], knee[0]))
            direction = unit(sub(target, hip[0]))
            distance = length(sub(target, hip[0]))
            if not self._reachable(hip, knee, ankle, target):
                raise ValueError("Unreachable foot target")
            along = (a*a - b*b + distance*distance) / (2*distance)
            bend = unit(project_plane(sub(knee[0], hip[0]), direction))
            new_knee = add(add(hip[0], mul(direction, along)),
                           mul(bend, math.sqrt(max(0, a*a-along*along))))
            # Preserve the old joint twist; only realign its limb direction.
            thigh_world = unit(qmul(align(sub(knee[0], hip[0]), sub(new_knee, hip[0])), hip[1]))
            shin_world = unit(qmul(align(sub(ankle[0], knee[0]), sub(target, new_knee)), knee[1]))
            result[names[0]] = unit(qmul(inverse(self.pose["pelvis"][1]), thigh_world))
            result[names[1]] = unit(qmul(inverse(thigh_world), shin_world))
            result[names[2]] = unit(qmul(inverse(shin_world), ankle[1]))
        return result
