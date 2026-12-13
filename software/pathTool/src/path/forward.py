
from lib import phased_paths

# Ripple gait: on each side the legs swing one after the other from rear to
# front, the left side is shifted by half a cycle. 4 legs on the ground,
# 5 for a moment whenever a leg sets down.

g_steps = 30
swing_steps = 10
y_radius = 25
z_radius = 25
x_radius = 0

# FR, R, RR, RL, L, FL
swing_start = (20, 10, 0, 15, 25, 5)

def path_generator():
    paths = phased_paths(g_steps, swing_steps, y_radius, z_radius, x_radius, swing_start)

    return paths, "shift", 20, (0, int(g_steps/2))
