
from lib import phased_paths

# Wave gait: one leg after the other, 5 legs on the ground.
# 72 steps x 20 ms = 1.44 s per cycle, each leg 0.24 s in the air, ~50 mm/s

g_steps = 72
swing_steps = 12
y_radius = 30
z_radius = 30
x_radius = 10

# order: RR, R, FR, RL, L, FL (legs 2, 1, 0, 3, 4, 5)
# FR, R, RR, RL, L, FL
swing_start = (24, 12, 0, 36, 48, 60)

def path_generator():
    paths = phased_paths(g_steps, swing_steps, y_radius, z_radius, x_radius, swing_start)

    return paths, "shift", 20, (0, int(g_steps/2))
