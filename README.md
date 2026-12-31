# COD-themed-human-radar

## What is it
So basically its a,

radar with a LD2410C which can detect humans from a 6m range even when they are still, as the module also detects micromovements.

It also has a 2.8 inch TFT for displaying the fancy ui for the COD themed radar.

Its equipped with a ESP32 S3 DEVKIT C1 N16R8 for delivering fast and powerful performance.

## BOM

| Item | Qty | Supplier | Cost/item | Total Cost | Link |
| :--- | :---: | :--- | :---: | :---: | :--- |
| ESP32 S3 | 1 | Robocraze | $10.00 | $10.00 | [Link](https://robocraze.com/products/7semi-esp32-s3-dev-boardc-1-n8r8-wifi-bluetooth-dual-usb-c-rgb-led?variant=48519036272864) |
| 2.8 inch TFT | 1 | Robu | $7.00 | $7.00 | [Link](https://robu.in/product/2-8-inch-tft-lcd-non-touch-display-modulesd-card-support/) |
| The LD2410C | 1 | Robu | $7.00 | $7.00 | [Link](https://robu.in/product/hi-link-hlk-ld2410c-p-smd22x16mm-sensor-modules-rohs/) |
| The enclosure CAD | 1 | Robu | $4.00 | $4.00 | [Link](https://robu.in/product/3d-printing-service1/) |
| The PCB | 5 | Robu | $1.80 | $9.00 | [Link](https://robu.in/product/online-pcb-manufacturing-service/) |
| CAD lid | 1 | Robu | $2.00 | $2.00 | [Link](https://robu.in/product/3d-printing-service1/) |
| Estimated total shipping | 1 | - | $4.00 | $4.00 | - |
| **Total** | **11** | | | **$43.00** | |

# Guide
###### This course will guide you for making the PROJECT.


## Kicad

### Schematic 
So the schematic looks like this:
<img width="1121" height="706" alt="sche" src="https://github.com/user-attachments/assets/d315d5a2-2b7b-4d6e-b438-7f49199457cb" />
You can do the connections according to this.
#### Symbols and footprints 
For the symbols and footprints you can check out the folder named Symbols and footprints (It has already been made its just a copy), execept for esp 32, it can be natively downloaded from kicad itself.


### Footprint assignment

So you can assign the footprints according to  this image:
<img width="1260" height="711" alt="foooot" src="https://github.com/user-attachments/assets/f77ef123-e165-41e8-9e55-2965204258bb" />

### PCB
So the initial start is like this:
<img width="1321" height="866" alt="hhhhhhhhhhhhhhhhh" src="https://github.com/user-attachments/assets/5c1a2eb3-057a-49fb-9c09-6619a27e2e4e" />


Now we need to arrange it in a user friendly manner, so either you can arrange it like this or any other way which suites you:

<img width="687" height="552" alt="ggg" src="https://github.com/user-attachments/assets/c13f520f-afae-468c-9b5d-9d963c50eb82" />

Now comes the easy part, drawing the pcb outlines, this we would need to switch our current layer to edge.cuts and draw our custom outline.

I drew it like this:

<img width="836" height="675" alt="aaaaaaa" src="https://github.com/user-attachments/assets/9bac2796-b04d-4c35-a778-4ea85b419fe2" />


Now comes the fun part routing, this has no restrictions, you can route it any way you want.

I have routed it like this:

<img width="587" height="701" alt="bbbbbb" src="https://github.com/user-attachments/assets/3df0e5da-1d81-4a5c-8faa-acfe0166e3e7" />

For the red traces switch to F.cu layer and press X on your keyboard and for blue switch to B.cu.

Now comes the really fun part drawings, you can customize your board drawings your way.

Like this:

<img width="531" height="639" alt="hhhhhhhhhhhhhhh" src="https://github.com/user-attachments/assets/20f427e8-e363-423f-866c-a7a16525a12e" />

For the drawing part you would need to switch over to F.silkscreen.

### CAD 

For this part you have no restrictions, you can use any modelling software like freeCAD or tinkercad.

For making things easier you can import the radar.step and build the enclosure on top of it.

I made mine like this:

The Body:
<img width="821" height="729" alt="color" src="https://github.com/user-attachments/assets/1af43e05-c7f9-4129-833d-e3f677a6f644" />

The lid:
<img width="664" height="768" alt="color2" src="https://github.com/user-attachments/assets/2c4070d6-005b-4e2a-9400-77e247d8baab" />


### Code 

For the code we would be using Arduino ide.

We can simply just copy and paste the code into arduino ide, set the board to esp32 s3 dev module and upload.

### final 3d view for PCB

<img width="1721" height="931" alt="3d view" src="https://github.com/user-attachments/assets/25f8e3f0-b539-4331-86d2-4a001852c4b9" />




## Problems I faced

I mainly faced problems in the CAD part as it was my first time designing an  enclosure for a PCB. The main problem was lifting the pcb up from the cad, so that the soldered pins dont clash with the CAD. It took me a time to figure it out but then I succeeded. With that I learnt how to design an enclosure in CAD.

# Built for half life


# Build week

So guys I finally built the project, sadly it cant show the exact position in x and y of a human but still it can show the distance, here are some looks:

<img width="1920" height="1080" alt="WIN_20261231_12_26_43_Pro" src="https://github.com/user-attachments/assets/94d72062-5c16-432d-b051-dd0f88c153d2" />

<img width="1920" height="1080" alt="WIN_20261231_12_26_34_Pro" src="https://github.com/user-attachments/assets/2857941b-c7d4-4c83-9bdf-2c9fe5dd9845" />

<img width="1920" height="1080" alt="WIN_20261231_12_27_34_Pro" src="https://github.com/user-attachments/assets/68b44cfa-da31-4c00-b628-15b99d49d4d2" />

<img width="1920" height="1080" alt="WIN_20261231_12_26_51_Pro" src="https://github.com/user-attachments/assets/26780095-0126-4b7d-b520-9e7fef39538f" />

<img width="1920" height="1080" alt="WIN_20261231_12_28_25_Pro" src="https://github.com/user-attachments/assets/86117b78-abc9-48ee-8558-31e1ee820399" />

Full working video:



https://github.com/user-attachments/assets/fe7815b0-addf-45a7-b432-06788d5eafd6


