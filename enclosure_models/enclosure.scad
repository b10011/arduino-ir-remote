$fn = 200;

remote_width = 30;
remote_height = 75;
remote_rounding = 1;
lid_thickness_min = 1;
lid_thickness_max = 3;
edge_width = 5;

// 26mm inner width (battery holder 25mm)
// (battery holder 52mm)

module rounded_box(w, d, h, r) {
    hull() {
    translate([r, r, r])
    sphere(r);
    
    translate([w - r, r, r])
    sphere(r);
    
    translate([r, d - r, r])
    sphere(r);
    
    translate([w - r, d - r, r])
    sphere(r);
    
    translate([r, r, h - r])
    sphere(r);
    
    translate([w - r, r, h - r])
    sphere(r);
    
    translate([r, d - r, h - r])
    sphere(r);
    
    translate([w - r, d - r, h - r])
    sphere(r);
    }
}

module lid() {
    difference() {
        rounded_box(remote_width, remote_height, 20, remote_rounding);
        
        translate([-1, -1, 12])
        cube([remote_width+2, remote_height+2, 30]);
        
        translate([remote_width / 2, -1, 5 / 2 + lid_thickness_max + 3])
        rotate([270, 0, 0])
        cylinder(d=5.25, h=20);
        
        translate([-1, 5, lid_thickness_max + 1])
        cube([remote_width+2, remote_height+2, 30]);
        
        translate([2, 5, lid_thickness_max])
        cube([remote_width-4, remote_height-5-2, 30]);
        
        for (i = [0:1:2]) {
            translate([0, 5 + i * 14, 0]) {
                translate([remote_width / 2 - 14 / 2, 0, lid_thickness_min])
                cube([14, 12.5, 10]);
                translate([remote_width / 2, 12.5 / 2, -1])
                cylinder(h=20, d=7.5);
                translate([remote_width / 2, 12.5 / 2, -0.01])
                cylinder(h=lid_thickness_min/2, d1=7.5+1, d2=7.5);
            }
        }
    }
    
    /*
    // Battery
    translate([remote_width / 2 - 25/2, 12, 3 + 6])
    %cube([25, 52.5, 13]);
    
    // Arduino
    translate([remote_width / 2 - 18.5/2, 38, 3 + 2])
    %cube([18.5, 34, 3]);
    */
    
    // Arduino mount
    translate([remote_width / 2 - 6/2, 45.5, 3])
    cube([6, 27.5-3, 2]);
    
    difference() {
        union() {
            // Battery holder (one side)
            translate([remote_width / 2 - 12.5, 5, 3])
            cube([2, 67.5, 9]);
            // Battery holder (one side)
            translate([remote_width / 2 + 12.5 - 2, 5, 3])
            cube([2, 67.5, 9]);
        }
        // Battery plus margins
        translate([remote_width / 2 - 26/2, 11.75, 3 + 6 - 0.25])
        cube([26, 53, 13]);
        
        translate([0, 8, 8])
        rotate([0, 90, 0])
        cylinder(d=2.25, h=100);
        
        translate([0, 68.5, 8])
        rotate([0, 90, 0])
        cylinder(d=2.25, h=100);
    }
}

module cover() {
    translate([0, 0, 13])
    difference() {
        translate([0, 0, -15])
        rounded_box(remote_width, remote_height, 25, remote_rounding);
        
        translate([-1, -1, -20])
        cube([remote_width + 2, remote_height + 2, 30-2-16.75]);
        
        translate([-1, -1, -20+8])
        cube([remote_width + 2, 6.25, 30-2-16.75]);
        
        translate([2, 2, -20-2])
        cube([remote_width - 4, remote_height - 4, 30]);
        
        // Hole
        translate([-2, 8, 8-13])
        rotate([0, 90, 0])
        cylinder(d=2.75, h=100);
        
        // Screw indent
        translate([-0.01, 8, 8-13])
        rotate([0, 90, 0])
        cylinder(d1=4.25, d2=2.75, h=1);
        // Screw indent
        translate([29.01, 8, 8-13])
        rotate([0, 90, 0])
        cylinder(d1=2.75, d2=4.25, h=1);
        
        // Hole
        translate([-2, 68.5, 8-13])
        rotate([0, 90, 0])
        cylinder(d=2.75, h=100);
        // Screw indent
        translate([-0.01, 68.5, 8-13])
        rotate([0, 90, 0])
        cylinder(d1=4.25, d2=2.75, h=1);
        // Screw indent
        translate([29.01, 68.5, 8-13])
        rotate([0, 90, 0])
        cylinder(d1=2.75, d2=4.25, h=1);
    }
}

lid();
cover();