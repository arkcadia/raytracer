#!/usr/bin/env python3
"""
Generate random primitives (spheres and boxes) in libconfig format.
Usage: python3 generate_primitives.py [total_count] [--spheres N] [--boxes N]
"""

import argparse
import random


def rand_color():
    return {
        "r": random.randint(0, 255),
        "g": random.randint(0, 255),
        "b": random.randint(0, 255),
    }


def rand_sphere():
    return {
        "x": random.randint(-100, 100),
        "y": random.randint(-100, 100),
        "z": random.randint(-100, 100),
        "r": random.randint(5, 25),
        "color": rand_color(),
    }


def rand_box():
    x1, y1, z1 = (
        random.randint(-100, 90),
        random.randint(-100, 90),
        random.randint(-100, 90),
    )
    size = random.randint(5, 30)
    return {
        "min": {"x": x1, "y": y1, "z": z1},
        "max": {"x": x1 + size, "y": y1 + size, "z": z1 + size},
        "color": rand_color(),
    }


def fmt_color(c, indent=""):
    return f"{{ r = {c['r']}; g = {c['g']}; b = {c['b']}; }}"


def fmt_sphere(s):
    color = fmt_color(s["color"])
    return (
        f"        {{ x = {s['x']}; y = {s['y']}; z = {s['z']}; "
        f"r = {s['r']}; color = {color}; }}"
    )


def fmt_box(b):
    mn, mx = b["min"], b["max"]
    color = fmt_color(b["color"])
    return (
        f"        {{ "
        f"min = {{ x = {mn['x']}; y = {mn['y']}; z = {mn['z']}; }}; "
        f"max = {{ x = {mx['x']}; y = {mx['y']}; z = {mx['z']}; }}; "
        f"color = {color}; }}"
    )


def generate(num_spheres: int, num_boxes: int) -> str:
    spheres = [rand_sphere() for _ in range(num_spheres)]
    boxes = [rand_box() for _ in range(num_boxes)]

    lines = ["primitives:", "{"]

    # Spheres block
    if spheres:
        lines.append("    spheres = (")
        for i, s in enumerate(spheres):
            suffix = "," if i < len(spheres) - 1 else ""
            lines.append(fmt_sphere(s) + suffix)
        lines.append("    );")

    # Boxes block
    if boxes:
        lines.append("    boxs = (")
        for i, b in enumerate(boxes):
            suffix = "," if i < len(boxes) - 1 else ""
            lines.append(fmt_box(b) + suffix)
        lines.append("    );")

    lines.append("};")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(
        description="Generate random primitives in libconfig format."
    )
    group = parser.add_mutually_exclusive_group()
    group.add_argument(
        "total",
        nargs="?",
        type=int,
        default=None,
        help="Total number of primitives (split ~50/50 between spheres and boxes).",
    )
    parser.add_argument(
        "--spheres", type=int, default=None, help="Exact number of spheres."
    )
    parser.add_argument(
        "--boxes", type=int, default=None, help="Exact number of boxes."
    )
    parser.add_argument(
        "-o", "--output", type=str, default=None, help="Write output to file."
    )
    args = parser.parse_args()

    # Resolve counts
    if args.spheres is not None or args.boxes is not None:
        num_spheres = args.spheres if args.spheres is not None else 0
        num_boxes = args.boxes if args.boxes is not None else 0
    elif args.total is not None:
        num_spheres = args.total // 2
        num_boxes = args.total - num_spheres
    else:
        # Default: 3 of each
        num_spheres, num_boxes = 3, 3

    result = generate(num_spheres, num_boxes)

    if args.output:
        with open(args.output, "w") as f:
            f.write(result + "\n")
        print(f"Written to {args.output}")
    else:
        print(result)


if __name__ == "__main__":
    main()
