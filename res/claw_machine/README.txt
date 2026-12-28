CLAW MACHINE

SETUP
1. Copy this whole folder into your project folder (next to the .vcxproj), named claw_machine.
2. Add ClawMachine.h to your project. example_main.cpp shows how to use it.

KEYS
WSAD   move left / right / back / forward
Space    go down and grab. Toy: close, go up, carry it with WSAD. No toy: straight back up, open
Space    while carrying a toy: open and drop it (into the pit if it is above the hole)
Click    on the token slot: insert a token, the keys work only after that
Click    on a toy in the pit: collect it, the machine turns off

LAMP (sphere on the roof, lights the scene)
no token: dark     token inserted: blue     toy in the pit: green / red, 0.5 s each

PARTS                PIVOT (origin)                         MOVES
cabinet.obj          floor, centre of the machine           -
glass.obj            same                                   -  (draw last, with blending)
floor.obj            same                                   -  (optional)
token_slot.obj       centre of its back                     placed at (3.1, 4.5, 5.0)
claw_rail.obj        height 17.355                          left / right
claw_trolley.obj     height 17.355                          left / right, back / forward
claw_cable.obj       top end, height 17.33, 1 unit long     follows the trolley, scale Y = length
claw_body.obj        where the cable is attached            all directions
claw_finger_1..3     hinge                                  with the body, rotate around Z
  hinges, relative to the body: (0, -0.956, 0)  (0, -0.956, 0.412)  (0, -0.956, -0.412)
  closed = 50 degrees: +50 for finger 1, -50 for fingers 2 and 3

All parts share claw_machine.mtl. Colours come from palette.png.

CREDIT (required by the licence, keep it in your project)
"Claw Machine" by hamdanbasri (https://sketchfab.com/hamdanbasri), CC BY 4.0
https://sketchfab.com/3d-models/claw-machine-3cfee69c4018495ebff080f055be28be
http://creativecommons.org/licenses/by/4.0/
Changes: split into parts, converted to .obj, recoloured with a palette, token slot added.
