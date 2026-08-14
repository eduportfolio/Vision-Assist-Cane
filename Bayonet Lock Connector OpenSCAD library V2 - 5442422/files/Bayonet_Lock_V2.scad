// Copyright by Alexandre da Silva Xavier
// simple bayonet cylindrical locking mechanism
// ver 2.0 - 21/10/2021 (dd/mm/yyyy)
// ===========================================



// What style of lock to produce, with the pin pointed inward ou outward?
pin_direction = "in"; //in or out?

//What to render
part_to_render = "lock"; //pin or lock?

//Render the mechanism with 2 to 6 locks / pins
number_of_pins = 2;

//Angular difference between shaft and lock
path_angle = 45; 

//Direction of the lock
turn_direction = "CW"; //CW or CCW?

//watch the difference between the numbers below, or your model will have holes in it. always remember that the pin size is a function of the diference between inner and outer diameters, as well as a function of the gap.
inner_radius = 5;
outer_radius = 10;

gap = 0.4; //only change this if you are confident on the precision of your printer

pin_radius = (outer_radius - inner_radius)/4; //Only change it if you are confident

//Height of the connector part
conn_height = 4;

//Height of the lip part
lip_height = 0;

detail = 48; //48 works better with Freecad

Bayonet ("pin", pin_direction, number_of_pins, path_angle, turn_direction, inner_radius, outer_radius, pin_radius, gap, conn_height, lip_height, detail);

//translate([outer_radius * 2.5,0,0]){Bayonet ("pin", pin_direction, number_of_pins, path_angle, turn_direction, inner_radius, outer_radius, pin_radius,  gap, conn_height, lip_height, detail);}


//=====================================================================
//MODULES FROM HERE. PLEASE DON'T CHANGE ANYTHING, IF YOU DON'T REALLY KNOW WHAT YOU'RE DOING


module Bayonet (part_to_render = "lock", pin_direction = "out", number_of_pins = 2, path_angle = 45, turn_direction = "CW", inner_radius = 7.5, outer_radius = 12.5, pin_radius = 1, gap = 0.4, depth = 10, lip_height = 1, detail = 48){

    //Don't mess with it
    item_height = depth*2 + lip_height;
    mid_radius = (inner_radius + outer_radius)/2;
    
    mid_in_radius = mid_radius - gap/2;
    mid_out_radius = mid_in_radius + gap;
    $fn = detail;
    
    union(){
        if(lip_height > 0){
            difference(){ //part lip 
                //external cylinder
                translate([0,0, -lip_height]) {
                cylinder(lip_height, outer_radius, outer_radius);
                }
                //internal cylinder
                translate([0,0, -lip_height-item_height / 100]) {
                    cylinder(item_height * 1.02, inner_radius, inner_radius);
                }
            }
        }
        if (pin_direction == "out"){
            if (part_to_render == "pin"){
                Bayonet_assy (part_to_render, pin_direction, number_of_pins, path_angle, turn_direction, mid_radius, pin_radius, gap, conn_height, detail);
                difference(){ 
                    //external cylinder
                    cylinder(item_height, mid_in_radius, mid_in_radius);
                    //internal cylinder
                    translate([0,0, -item_height / 100]) {
                        cylinder(item_height * 1.02, inner_radius, inner_radius);
                    }
                }
            } else if (part_to_render == "lock"){
                difference(){
                    //external cylinder   
                    cylinder(item_height, outer_radius, outer_radius);
                    //internal cylinder   
                    translate([0,0, -item_height / 100]) {
                        cylinder(item_height + (item_height / 50), mid_out_radius, mid_out_radius);
                    }
                    Bayonet_assy (part_to_render, pin_direction, number_of_pins, path_angle, turn_direction, mid_radius, pin_radius, gap, conn_height, detail);
                 }
            }

        } else if (pin_direction == "in"){
            if (part_to_render == "pin"){
                Bayonet_assy (part_to_render, pin_direction, number_of_pins, path_angle, turn_direction, mid_radius, pin_radius, gap, conn_height, detail);
                difference(){
                    //external cylinder   
                    cylinder(item_height, outer_radius, outer_radius);
                    //internal cylinder   
                    translate([0,0, -item_height / 100]) {
                        cylinder(item_height + (item_height / 50), mid_out_radius, mid_out_radius);
                    }
                 }
            } else if (part_to_render == "lock"){
                difference(){
                    //external cylinder
                    cylinder(item_height, mid_in_radius, mid_in_radius);
                    //internal cylinder
                    translate([0,0, -item_height / 100]) {
                        cylinder(item_height * 1.02, inner_radius, inner_radius);
                    }
                Bayonet_assy (part_to_render, pin_direction, number_of_pins, path_angle, turn_direction, mid_radius, pin_radius, gap, conn_height, detail);
                }
            }
        }
    }
}


module Bayonet_assy (part_to_render = "lock", pin_direction = "out", number_of_pins = 2, path_angle = 45, turn_direction = "CW", mid_radius = 10, pin_radius = 1.25, gap = 0.4, depth = 10, detail = 48){

    //Don't mess with it
    mid_in_radius = mid_radius - gap/2;
    mid_out_radius = mid_in_radius + gap;
    shaft_radius = pin_radius + gap/2;

    $fn = detail;
    //pi = 3.14159265359;
    
    interface_radius = (pin_direction == "out") ? mid_in_radius : (pin_direction == "in") ? mid_out_radius : 0;
    
    pin_position = (pin_direction == "out") ? mid_in_radius : (pin_direction == "in") ? mid_out_radius : 0;
    
    for (runs = [0:number_of_pins-1]){
        angle = 360/number_of_pins * runs;
        rotate([0,0,angle]){
            if (part_to_render == "lock"){   //render lock part
                difference(){
                    union(){
                        //vertical shaft cylinder
                        translate([interface_radius, 0, depth]){
                            cylinder(depth + shaft_radius, shaft_radius, shaft_radius);
                        }
                        //turn sphere
                        translate([interface_radius,0,depth]){
                            difference(){
                                sphere(shaft_radius);
                                cylinder(shaft_radius*2, shaft_radius*2,shaft_radius*2);}

                        }
                        //curved path
                        add_angle1 = (pin_direction == "in") ? atan2(shaft_radius - gap/2,mid_radius) : atan2(shaft_radius- gap/4,mid_radius);
                        thorus_angle = (turn_direction == "CW") ? -(path_angle + add_angle1): path_angle + add_angle1;
                            translate([0, 0, depth]){
                                rotate_extrude(angle = thorus_angle, convexity = 10){
                                    translate([interface_radius, 0, 0]){
                                        circle(r = shaft_radius);
                                    }
                                }
                            }
                    }

                    //lock
                    lock_pos = (interface_radius == mid_out_radius) ? interface_radius-pin_radius-gap/2 : (interface_radius == mid_in_radius) ? interface_radius+pin_radius : 0;

                    add_angle2 = (pin_direction == "in") ? atan2(shaft_radius - gap/2,mid_radius) : atan2(shaft_radius - 1.5*gap,mid_radius);
                    lock_angle = (turn_direction == "CW") ? -(path_angle - add_angle2): path_angle - add_angle2;
                    x = cos(lock_angle) * lock_pos;
                    y = sin(lock_angle) * lock_pos;
                    z = depth-shaft_radius;
                    translate([x,y,z]){
                        cylinder(2*shaft_radius, gap, gap);
                    }
                    
                }
            } 
            else if (part_to_render == "pin"){   //render pin part
                //pin
                translate([pin_position,0,depth]){
                     sphere (pin_radius);
                }
            }
        }
    }
 }