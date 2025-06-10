import numpy as np
from lxml import etree

def euler_to_quat(yaw, pitch, roll):
    """Convert yaw (Z), pitch (Y), roll (X) in radians to quaternion (MuJoCo order: x, y, z, w)"""
    cy = np.cos(yaw * 0.5)
    sy = np.sin(yaw * 0.5)
    cp = np.cos(pitch * 0.5)
    sp = np.sin(pitch * 0.5)
    cr = np.cos(roll * 0.5)
    sr = np.sin(roll * 0.5)

    qw = cr * cp * cy + sr * sp * sy
    qx = sr * cp * cy - cr * sp * sy
    qy = cr * sp * cy + sr * cp * sy
    qz = cr * cp * sy - sr * sp * cy
    return [qw, qx, qy, qz]

def generate_hollow_cylinder_mjcf(filename, N=16, r_inner=0.2, r_outer=0.25, height=0.4, inclination_deg=0.0):
    assert r_outer > r_inner, "Outer radius must be greater than inner radius"

    # Parameters
    angle_step = 2 * np.pi / N
    wall_thickness = r_outer - r_inner
    arc_length = 2 * np.pi * ((r_inner + r_outer) / 2) / N
    box_width = arc_length * 0.95
    box_depth = wall_thickness
    box_height = height

    radius = (r_inner + r_outer) / 2
    inclination_rad = np.radians(inclination_deg)

    mujoco = etree.Element("mujoco", model="hollow_cylinder")
    worldbody = etree.SubElement(mujoco, "worldbody")
    body = etree.SubElement(worldbody, "body", name="hollow_cylinder", pos="0 0 0")

    for i in range(N):
        theta = i * angle_step

        # Bottom center of the box
        x = radius * np.cos(theta)
        y = radius * np.sin(theta)

        # Compute box orientation:
        # First rotate around Z to point outward, then tilt (pitch) by inclination angle
        yaw = theta
        pitch = -inclination_rad  # tilt away from center
        roll = 0
        quat = euler_to_quat(yaw, pitch, roll)
        quat_str = " ".join(f"{q:.6f}" for q in quat)

        # Adjust position to keep bottom edge at radius
        z = 0
        dz = (box_height / 2) * np.sin(inclination_rad)
        dx = (box_height / 2) * np.cos(inclination_rad) * np.cos(theta)
        dy = (box_height / 2) * np.cos(inclination_rad) * np.sin(theta)

        pos = [x + dx, y + dy, z + dz]
        pos_str = " ".join(f"{p:.4f}" for p in pos)

        size_str = f"{box_depth/2:.4f} {(box_width/1.5):.4f} {box_height/2:.4f}"

        etree.SubElement(
            body, "geom",
            type="box",
            size=size_str,
            pos=pos_str,
            quat=quat_str,
            rgba="0.6 0.6 0.6 1",
            contype="1",
            conaffinity="1"
        )

    # Write to file
    tree = etree.ElementTree(mujoco)
    with open(filename, "wb") as f:
        f.write(etree.tostring(tree, pretty_print=True))

import numpy as np
from lxml import etree

def generate_hollow_ellipse_mjcf(filename, N=32, rx=0.25, ry=0.2, thickness=0.05, height=0.4, inclination_deg=0.0):
    assert thickness > 0 and rx > thickness and ry > thickness, "Thickness must be smaller than ellipse radii"

    inclination_rad = np.radians(inclination_deg)
    angle_step = 2 * np.pi / N

    # Outer and inner ellipse radii
    rx_outer, ry_outer = rx, ry
    rx_inner, ry_inner = rx - thickness, ry - thickness

    mujoco = etree.Element("mujoco", model="hollow_ellipse")
    worldbody = etree.SubElement(mujoco, "worldbody")
    body = etree.SubElement(worldbody, "body", name="hollow_ellipse", pos="0 0 0")

    for i in range(N):
        theta = i * angle_step

        # Bottom edge center
        x_inner = rx_inner * np.cos(theta)
        y_inner = ry_inner * np.sin(theta)
        x_outer = rx_outer * np.cos(theta)
        y_outer = ry_outer * np.sin(theta)
        x_center = (x_inner + x_outer) / 2
        y_center = (y_inner + y_outer) / 2

        # Direction vector (normal from inner to outer)
        dx = x_outer - x_inner
        dy = y_outer - y_inner
        norm = np.sqrt(dx**2 + dy**2)
        dir_x = dx / norm
        dir_y = dy / norm

        # Orientation
        yaw = np.arctan2(dir_y, dir_x)
        # pitch = -inclination_rad  # tilt outward
        roll = 0
        pitch = 0
        quat = euler_to_quat(roll, pitch, yaw)
        quat_str = " ".join(f"{q:.6f}" for q in quat)

        # Position shift due to tilt
        dz = (height / 2) * np.sin(inclination_rad)
        dx_shift = (height / 2) * np.cos(inclination_rad) * dir_x
        dy_shift = (height / 2) * np.cos(inclination_rad) * dir_y
        pos = [x_center + dx_shift, y_center + dy_shift, dz]
        pos_str = " ".join(f"{p:.3f}" for p in pos)

        # Estimate local arc length for width
        arc_length = 2 * np.pi * np.sqrt(rx**2 + ry**2) / (2 * N)
        box_width = arc_length * 0.95
        size_str = f"{box_width/2:.4f} {thickness/2:.4f} {height/2:.4f}"

        etree.SubElement(
            body, "geom",
            type="box",
            size=size_str,
            pos=pos_str,
            quat=quat_str,
            rgba="0.4 0.6 0.8 1",
            contype="1",
            conaffinity="1"
        )

    # Save MJCF
    tree = etree.ElementTree(mujoco)
    with open(filename, "wb") as f:
        f.write(etree.tostring(tree, pretty_print=True))

# Example usage
# generate_hollow_ellipse_mjcf(
#     "hollow_ellipse_thick.xml",
#     N=16,
#     rx=0.08,
#     ry=0.06,
#     thickness=0.05,
#     height=0.4,
#     inclination_deg=0
# )


# Example usage
generate_hollow_cylinder_mjcf(
    "hollow_cylinder_inclined.xml",
    N=16,
    r_inner=0.085,
    r_outer=0.09,
    height=0.045,
    inclination_deg=-30  # tilt boxes 15 degrees outward
)
