// 3D-printed enclosure for the AYAB Silver Reed ESP32-C3 board (v0.6, USB-C PD power input).
//
// Frame: X = KiCad x, Y = -KiCad y, Z = 0 at the underside of the PCB.
// Positions are written in KiCad coordinates and converted by kp() / kbox(),
// so they can be copied straight from the PCB editor.

// "assembly", "exploded", "tray", "lid", "cap", "usb_cover" (in place)
// "tray_print", "lid_print", "cap_print", "usb_cover_print" (print orientation)
part = "assembly";
// Connector of the cap: "DIN-704-M10" or "SDS-70J"
din = "DIN-704-M10";
// STL of the populated board, shown in the assembly views only
board_stl = "";

/* [Board] */
pcb = [100, 46.66, 171.58, 94];  // x0, y0, x1, y1 (KiCad)
pcb_t = 1.6;
holes = [[104, 62], [104, 90.5], [166, 69.3]];  // MH1, MH2, MH3

/* [Shell] */
wall = 2;
gap = 0.3;      // around the PCB
gap_usb = 0.5;  // USB / antenna side: the module overhangs the PCB by 0.25
z_bottom = -5.5;
z_floor = -3.5;  // the longest pin reaches -2.31
z_joint = 3.3;   // centre of the USB-C shell
z_ceil = 13.2;   // kept from the DC jack version (12.6); the tallest part is now J7 (8.5 mm socket, z = 10.1)
z_top = 15.2;
z_cap_ceil = 23.2;  // top of the DIN opening in the tray and lid walls; the cap heights are set per connector
r_out = 3;
r_in = 0.5;  // the PCB corners are square
joint_gap = 0.15;  // the walls don't touch: the screws clamp the PCB

/* [Screws: M3 round head (pan or button), threaded into the plastic] */
screw_clear = 3.4;
screw_head = 6.6;  // heads up to 6 mm wide
head_depth = 3.2;  // and 3 mm high: they sit below the surface
layer = 0.2;       // print layer, for the bridges above the head recess
screw_pilot = 2.5;
pilot_depth = 11.8;  // M3x12; M3x14 at most (an M3x16 would hit the lid)
post_d = 7;
post_base_d = 10;  // thicker around the head recess
post_base_h = head_depth - (z_floor - z_bottom) + 0.2;
column_d = 6.6;

/* [Fit] */
lip_gap = 0.15;
lip_t = 1;
tongue_gap = 0.15;
engrave = 0.6;

/* [Ribs] */
rib_w = 1.2;
rib_pitch = 2.4;

$fn = 48;
e = 0.01;

// Inside faces of the walls, in KiCad coordinates
ix0 = pcb[0] - gap;
iy0 = pcb[1] - gap_usb;
ix1 = pcb[2] + gap;
iy1 = pcb[3] + gap;
// Outside faces
ox0 = ix0 - wall;
oy0 = iy0 - wall;
ox1 = ix1 + wall;
oy1 = iy1 + wall;

// Inside of the DIN cap: open towards the socket
cap_x = 151.5;
cap_y = 71.9;

usb = [156, 3.32];        // x, z of the shell centre
pwr = [80, 3.32];         // USB-C PD power input J6: KiCad y, z of the shell centre
// Status LEDs D4, D5, D6, emitting sideways through the DIN-side edge:
// y centre, half width of the lens
leds = [[50.4, 1.15], [58.7, 1.51], [67, 1.51]];

module kp(p) translate([p[0], -p[1], 0]) children();

// Box between two KiCad corners and two heights
module kbox(x0, y0, x1, y1, z0, z1)
    translate([x0, -y1, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);

module krrect(x0, y0, x1, y1, r)
    translate([x0 + r, -y1 + r]) offset(r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]);

module outer(z0, z1)
    translate([0, 0, z0]) linear_extrude(z1 - z0) krrect(ox0, oy0, ox1, oy1, r_out);

module inner(z0, z1)
    translate([0, 0, z0]) linear_extrude(z1 - z0) krrect(ix0, iy0, ix1, iy1, r_in);

// --- openings shared by the tray and the lid ---------------------------------

// Rounded slot through the USB side, w x h, centred on the connector
module usb_slot(w, h, r, y0, y1)
    translate([usb[0], -y0, usb[1]]) rotate([90, 0, 0])
        linear_extrude(y1 - y0)
            offset(r) square([w - 2 * r, h - 2 * r], center = true);

// Same, through the jack side (J6, power input)
module pwr_slot(w, h, r, x0, x1)
    translate([x0, -pwr[0], pwr[1]]) rotate([90, 0, 90])
        linear_extrude(x1 - x0)
            offset(r) square([w - 2 * r, h - 2 * r], center = true);

module openings() {
    // USB-C: shell-sized hole, then a pocket for the cable overmould
    usb_slot(9.6, 3.8, 1.6, oy0 - 1, iy0 + 0.5);
    usb_slot(13.4, 8, 2, oy0 - 1, oy0 + 1.2);
    // USB-C power input: same openings as the data port
    pwr_slot(9.6, 3.8, 1.6, ox0 - 1, ix0 + 0.5);
    pwr_slot(13.4, 8, 2, ox0 - 1, ox0 + 1.2);
    // DIN: nothing in front of the socket
    kbox(ix1 - e, cap_y, ox1 + 1, iy1, 1.35, z_cap_ceil);
}

// Status LEDs: a notch in the top of the tray wall in front of each lens
// (the LED bodies reach z = 3.6), closed above by the lid wall
module led_windows()
    for (l = leds) kbox(ix1 - e, l[0] - l[1] - 0.5, ox1 + 1, l[0] + l[1] + 0.5, pcb_t, z_joint + 1);

// --- knitted-rib texture -----------------------------------------------------

module groove(x, y, z0 = z_bottom + 1.5, z1 = z_top - 1.5)
    // Turned by half a facet: no vertex may lie exactly in the wall plane
    translate([x, -y, z0]) rotate(360 / 32) cylinder(d = rib_w, h = z1 - z0, $fn = 16);

// The lid has a smooth area next to the power input, for the label
module ribs(label_area = false) {
    for (x = [ox0 + 5 : rib_pitch : ox1 - 5]) {
        groove(x, oy1);
        if (abs(x - usb[0]) > 8.5) groove(x, oy0);
    }
    for (y = [oy0 + 5 : rib_pitch : oy1 - 5]) {
        if (abs(y - pwr[0]) > 8.5
            && !(label_area && y > 71 && y < pwr[0])) groove(ox0, y);
        // No groove on the DIN side: it would leave thin slivers next to the LED windows
    }
}

// Some grooves go through the lid walls, for ventilation
module vents() {
    for (i = [0 : 30]) {
        x = ox0 + 5 + i * rib_pitch;
        if (x > 111 && x < 144)
            kbox(x - rib_w / 2, iy1 - 1, x + rib_w / 2, oy1 + 1, 6, 11.5);
        if (x > 109 && x < 144)
            kbox(x - rib_w / 2, oy0 - 1, x + rib_w / 2, iy0 + 1, 6, 11.5);
    }
}

// --- tray --------------------------------------------------------------------

module tray() {
    difference() {
        union() {
            difference() {
                outer(z_bottom, z_joint - joint_gap);
                inner(z_floor, z_joint + 1);
            }
            // Kept inside the walls: the MH3 base is wider than the space there
            intersection() {
                kbox(ix0 - 1, iy0 - 1, ix1 + 1, iy1 + 1, z_floor - 1, 1);
                for (h = holes) kp(h) translate([0, 0, z_floor - e]) {
                    cylinder(d = post_d, h = -z_floor + e);
                    cylinder(d = post_base_d, h = post_base_h);
                    translate([0, 0, post_base_h - e])
                        cylinder(d1 = post_base_d, d2 = post_d, h = (post_base_d - post_d) / 2);
                }
            }
            // Corner rests on the right, next to the DIN and the USB-C
            kbox(169.3, 92.2, ix1 + e, iy1 + e, z_floor - e, -0.1);
            kbox(169.3, iy0 - e, ix1 + e, 48.8, z_floor - e, -0.1);
        }
        for (h = holes) kp(h) {
            translate([0, 0, z_bottom - 1]) cylinder(d = screw_clear, h = 10);
            translate([0, 0, z_bottom - e]) cylinder(d = screw_head, h = head_depth + e);
            // Two bridged layers carry the edge of the hole: no supports needed.
            // Slightly off the recess and hole sizes, to avoid coincident faces.
            translate([0, 0, z_bottom + head_depth - 0.1]) {
                w = screw_clear + 0.04;
                linear_extrude(layer + 0.1) intersection() {
                    circle(d = screw_head - 0.1);
                    square([screw_head + 1, w + 0.04], center = true);
                }
                linear_extrude(2 * layer + 0.1) square(w, center = true);
            }
        }
        openings();
        led_windows();
        ribs();
    }
}

// --- lid ---------------------------------------------------------------------

// Length of locating lip against an inside wall: 45 degree chamfer above the
// joint, so it prints without supports. Corners are on the inside face.
module lip(x0, y0, x1, y1, dx, dy, z0 = pcb_t + 0.4) {
    module slab(a, b, z, h)
        kbox(min(x0 + a * dx, x1 + b * dx), min(y0 + a * dy, y1 + b * dy),
             max(x0 + a * dx, x1 + b * dx), max(y0 + a * dy, y1 + b * dy), z, z + h);
    far = lip_gap + lip_t;
    slab(lip_gap, far, z0, z_joint + 1 - z0);
    hull() {
        slab(-0.2, far, z_joint + joint_gap, 0.85);
        slab(-0.2, 0.05, z_joint + 1 + far, e);
    }
}

module lips() {
    lip(102, iy0, 118, iy0, 0, 1);    // USB side, left of the antenna
    lip(106, iy1, 145, iy1, 0, -1);   // opposite side
    lip(ix0, 49, ix0, 72, 1, 0);      // jack side
    // DIN side: between the LEDs, never in front of a lens, and above
    // R26, C19 and C20 (0603, at most 0.9 mm high)
    lip(ix1, 52.2, ix1, 56.1, -1, 0, pcb_t + 1.2);
    lip(ix1, 61.3, ix1, 64.3, -1, 0, pcb_t + 1.2);
}

// Thickened: the bold strokes alone are too thin for a 0.4 mm nozzle
module label(s, size)
    offset(delta = 0.1) text(s, size = size, font = "Liberation Sans:style=Bold",
         halign = "center", valign = "center");

// Engrave a 2D shape in the jack side or in the USB side, readable from outside
module on_jack_side(y, z)
    translate([ox0 + engrave, -y, z]) rotate([90, 0, -90]) linear_extrude(1) children();

module on_usb_side(x, z)
    translate([x, -oy0 - engrave, z]) rotate([90, 0, 180]) linear_extrude(1) children();

// AYAB logo, from the silkscreen on the back of the board (26.06 x 8.4 mm)
logo_size = [26.06, 8.4];
logo_w = 62;

module logo(cx, cy) {
    k = logo_w / logo_size[0];
    kp([cx, cy]) translate([0, 0, z_top - engrave]) linear_extrude(1) {
        // Joins the pixels that only touch at a corner
        offset(delta = 0.04) scale(k) translate(-logo_size / 2)
            import("ayab-logo.svg", id = "letters");
        // Thickens the thin strokes, for a 0.4 mm nozzle
        offset(delta = 0.05) scale(k) translate(-logo_size / 2)
            import("ayab-logo.svg", id = "tagline");
    }
}

module lid() {
    difference() {
        union() {
            difference() {
                outer(z_joint + joint_gap / 2, z_top);
                inner(z_joint - 1, z_ceil);
            }
            lips();
            for (h = holes) kp(h)
                translate([0, 0, pcb_t]) cylinder(d = column_d, h = z_ceil - pcb_t + e);
        }
        for (h = holes) kp(h)
            translate([0, 0, pcb_t - e]) {
                cylinder(d = screw_pilot, h = pilot_depth);
                cylinder(d1 = screw_pilot + 0.8, d2 = screw_pilot, h = 0.6);
            }
        // Below the joint, the MH3 column stays clear of the tray wall
        kbox(ix1 - lip_gap, holes[2][1] - 5, ox1 + 1, holes[2][1] + 5,
             pcb_t - 1, z_joint + joint_gap / 2);
        // Opening under the cap; it also trims the MH3 column next to the DIN
        kbox(cap_x, cap_y, ix1 + e, iy1, z_joint - 2, z_top + 1);
        openings();
        ribs(label_area = true);
        vents();

        // Centred on the width, between the USB side and the cap
        logo((ox0 + ox1) / 2, (oy0 + cap_y - wall) / 2);
        // Above the cable pocket, which reaches z = 7.32
        on_jack_side(pwr[0], 13.1) label("POWER", 3);
        on_jack_side(pwr[0], 9.4) label("PD 15V", 3);
        on_usb_side(usb[0], 11.05) label("USB", 4);
    }
}

// --- DIN caps, glued on the lid: one per connector --------------------------
//
// The cap closes the DIN side: a front plate drops into the opening of the
// tray and lid walls and leaves only a round hole in front of the socket.

// name, front face (KiCad x), top of the body (z, highest value), socket axis (z), depth.
// Both sockets: axis 10 mm above the PCB, centred on J5 (y = 82.8).
// DIN-704-M10 (HOOYA drawing): front 12.2 mm ahead of the 1-2-3 pin row,
//   19.5 mm high on the drawing, 20 mm measured.
// SDS-70J (Same Sky SDS-J datasheet, p. 4): front 2.5 mm ahead of the ground
//   pins, 21.1 +/- 0.3 mm high.
dins = [
    ["DIN-704-M10", 171.4, pcb_t + 20, pcb_t + 10, 18.8],
    ["SDS-70J", 171.7, pcb_t + 21.1 + 0.3, pcb_t + 10, 18.5],
];
din_y = 82.8;
// Hole for the plug, centred on the socket. The plug overmould must fit
// through it to plug in fully: measure it before printing.
din_hole_d = 18;
plate_gap = 0.15;  // between the front plate and the wall opening

function din_spec(name) = dins[search([name], dins)[0]];
function cap_ceil(d) = d[2] + 0.4;
function cap_top(d) = cap_ceil(d) + 2;

module cap(name = din) {
    d = din_spec(name);
    assert(d[1] + 0.15 < ix1, "the front plate would touch the DIN socket");
    ceil = cap_ceil(d);
    top = cap_top(d);
    cx0 = cap_x - wall;
    cy0 = cap_y - wall;
    difference() {
        intersection() {
            union() {
                translate([0, 0, z_top]) linear_extrude(top - z_top)
                    krrect(cx0, cy0, ox1 + 10, oy1 + 10, 2);
                // Front plate, in the opening of the tray and lid walls
                kbox(ix1, cap_y + plate_gap, ox1 + 1, iy1 - plate_gap,
                     1.35 + plate_gap, z_top + e);
            }
            outer(0, top);
        }
        kbox(cap_x, cap_y, ix1, iy1, z_top - 1, ceil);
        // Plug hole
        translate([ix1 - 1, -din_y, d[3]]) rotate([0, 90, 0])
            cylinder(d = din_hole_d, h = wall + 2, $fn = 96);
        for (y = [cy0 + 4 : rib_pitch : oy1 - 3])
            translate([cx0 + 4, -y, top]) rotate([0, 90, 0])
                rotate(360 / 32) cylinder(d = rib_w, h = 40, $fn = 16);
    }
    // Tongue against the back edge of the lid opening: with the front plate in
    // the wall opening, it sets the cap's position. It stays behind the DIN
    // body (18.8 mm deep for the DIN-704-M10, 18.5 at most for the SDS-70J),
    // and starts at the cap ceiling, to print without supports.
    t0 = tongue_gap;
    t1 = min(tongue_gap + 1, d[1] - d[4] - 0.2 - cap_x);
    z0 = z_ceil + 0.2;
    kbox(cap_x + t0, cap_y + plate_gap, cap_x + t1, iy1 - plate_gap, z0, ceil + e);
}

// --- USB-C cover, for the J1 port (flashing) --------------------------------
//
// A plate in the cable pocket of the USB-C opening, held by a hollow tip pushed
// into the receptacle: hollow, to go around its centre tongue (0.7 mm thick,
// 6.7 mm wide). The plate stands proud of the wall, and its edge gets narrower
// towards the wall: a fingernail hooks under it to pull the cover out.
// Built in its own frame: outer face at z = 0, tip along +z.

usb_cover_gap = 0.15;      // around the plate, in the pocket
usb_pocket = [13.4, 8, 2, 1.2];  // pocket of the opening: w, h, r, depth
usb_front = 46.03;         // front of the J1 shell (KiCad y), from the board model
usb_tip = [8.2, 2.4];      // outside of the tip: USB-C plug shell, 8.25 x 2.4 nominal
usb_tip_wall = 0.6;
usb_tip_depth = 2.8;       // into the receptacle: its tongue gets thicker 3.2 mm behind the front
usb_grip = 0.6;            // the plate stands this much proud of the wall
usb_undercut = 0.35;       // narrowing of the proud part, from its face to the wall

// r is kept a little under h / 2: offset() of an empty square is empty
module rrect(w, h, r) let (q = min(r, h / 2 - 0.01, w / 2 - 0.01))
    offset(q) square([w - 2 * q, h - 2 * q], center = true);

module usb_cover_local() {
    g = usb_cover_gap;
    t = usb_pocket[3];
    p = usb_grip;
    u = usb_undercut;
    l = usb_front - (oy0 + t) + usb_tip_depth;  // tip length, from the plate
    tw = usb_tip[0];
    th = usb_tip[1];
    pw = usb_pocket[0] - 2 * g;
    ph = usb_pocket[1] - 2 * g;
    pr = usb_pocket[2] - g;
    difference() {
        union() {
            // Proud part: full size on the face, narrower at the wall.
            // Same size as the pocket on the face, so it hides the gap around it.
            hull() {
                linear_extrude(0.2) rrect(pw, ph, pr);
                translate([0, 0, p - e]) linear_extrude(e) rrect(pw - 2 * u, ph - 2 * u, pr - u);
            }
            translate([0, 0, p - e]) linear_extrude(t + e) rrect(pw, ph, pr);
            translate([0, 0, p + t - e]) {
                linear_extrude(l - 0.5 + e) rrect(tw, th, th / 2);
                // Lead-in
                translate([0, 0, l - 0.5])
                    linear_extrude(0.5, scale = [(tw - 0.4) / tw, (th - 0.3) / th])
                        rrect(tw, th, th / 2);
            }
        }
        translate([0, 0, p + t - 0.4])
            linear_extrude(l + 1)
                rrect(tw - 2 * usb_tip_wall, th - 2 * usb_tip_wall, (th - 2 * usb_tip_wall) / 2);
    }
}

// In place: local x = KiCad x, local y = up, local z = into the wall
module usb_cover()
    multmatrix([[1, 0, 0, usb[0]], [0, 0, -1, -(oy0 - usb_grip)], [0, 1, 0, usb[1]]])
        usb_cover_local();

// --- views -------------------------------------------------------------------

module board()
    if (board_stl != "") color("seagreen") import(board_stl);

module place(flip_z) translate([-(ox0 + ox1) / 2, (oy0 + oy1) / 2, -flip_z]) children();

if (part == "tray") tray();
else if (part == "lid") lid();
else if (part == "cap") cap();
else if (part == "tray_print") place(z_bottom) tray();
else if (part == "lid_print") rotate([180, 0, 0]) place(z_top) lid();
else if (part == "cap_print") rotate([180, 0, 0]) place(cap_top(din_spec(din))) cap();
else if (part == "usb_cover") usb_cover();
else if (part == "usb_cover_print") usb_cover_local();
else {
    d = part == "exploded" ? 1 : 0;
    color("dimgray") translate([0, 0, -22 * d]) tray();
    board();
    color("gainsboro") translate([0, 0, 25 * d]) lid();
    color("gainsboro") translate([0, 0, 40 * d]) cap();
    color("gainsboro") translate([0, 20 * d, 0]) usb_cover();
}
