# Z5730M-Nixie-clock

## list of contents
1. [Links](#links)
2. [Nixie lamps](#nixie-lamps)
3. [Driver](#driver)
4. [MCU](#mcu)
5. [Power supply](#power-supply)
6. [BOM links](#bom-links)
7. [Stackup](#stack-up)
8. [To Fix in V2.1](#To-Fix-in-V2.1)
9. [Firmware (PlatformIO)](#firmware-platformio)

---

## Links
* [Z5730M (RFT) Nixie Röhre / Nixie Tube](https://www.tube-tester.com/sites/nixie/data/z5730m/z5730m.htm)
* [74141 BCD decoder](https://kevinrye.net/index_files/driving_a_nixie_with_a_74141_bcd_decoder.php)'
* [74141 datasheets](https://www.tube-tester.com/sites/nixie/74141-NDT/74141-NDT.htm)
* [Hackaday.io power v1](https://hackaday.io/project/162301/logs)
* [Hackaday.io power v2](https://hackaday.io/project/170962-nixie-tube-170-v-flyback-dc-dc-power-converter#j-discussions-title)
## Nixie lamps Z5730M
![alt text](image.png)
![alt text](image-1.png)
![alt text](image-3.png)
![alt text](image-8.png)

### Pinout
![alt text](image-4.png)
### Datasheet 
![alt text](image-5.png)
## Driver
![alt text](image-2.png)

### truth table
![alt text](image-6.png)
### Pinout
![alt text](image-7.png)
## MCU
ESP32-S3-WROOM-1-N16R2

ESP Hardware Design Guidelines - https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/index.html
![alt text](image-9.png)
![alt text](image-10.png)


## Power supply
Woking voltage for Z5730M is 140V, power supply will be 170V, cathode current for this type is 2mA.
R = Vcc-Vworking / I = (170-140) / 0.002 = 15kOhm



## BOM links

dip16 socket - https://www.digikey.pl/pl/products/detail/te-connectivity-amp-connectors/1-2199298-4/5022041?gclsrc=aw.ds&gad_source=1&gad_campaignid=20228863357&gbraid=0AAAAADrbLlhwpbC1IhmJ-bvT1xEubTayN&gclid=Cj0KCQiAtfXMBhDzARIsAJ0jp3AqTFtrzFdLOggFWOhUBCsz4lLAxhBbSbIDusreV6ZxRz36MtxcVf8aAlY8EALw_wcB

Pins for nixie - https://www.digikey.pl/en/products/detail/mill-max-manufacturing-corp/9407-0-15-15-11-27-10-0/437935

15kOhm resistor - https://www.digikey.pl/pl/products/detail/vishay-dale/RCS060315K0FKEA/5866942

[old]SparkFun 16347 LED - https://www.digikey.pl/pl/products/detail/sparkfun-electronics/16347/11630204

1312121320437 LED - https://www.mouser.pl/ProductDetail/Wurth-Elektronik/1312121320437?qs=1Kr7Jg1SGW9FZo2HVWCSEg%3D%3D

ESP32-S3-WROOM-1-N16R2 - https://www.digikey.pl/pl/models/16162644

kondensator 0603 C0603C104K5RACTU - https://www.digikey.pl/pl/products/detail/kemet/C0603C104K5RACTU/1465594

przycisk TL6340AF160Q - https://www.digikey.pl/pl/products/detail/e-switch/TL6340AF160Q/11684842

??? TVS - USBLC6-2SC6

USB c GSB1C41110SSHR - https://www.digikey.pl/pl/products/detail/amphenol-cs-commercial-products/GSB1C41110SSHR/21623839

DA2032-ALD - https://www.mouser.pl/ProductDetail/Coilcraft/DA2032-ALD?qs=ZYnrCdKdyefv4mcPD%252BT0WQ%3D%3D

BSC059N04LS6ATMA1 - https://www.mouser.pl/ProductDetail/Infineon-Technologies/BSC059N04LS6ATMA1?qs=l7cgNqFNU1gTc6YzL5OQog%3D%3D

dioda VS-3EMH06-M3 - https://www.mouser.pl/ProductDetail/Vishay-Semiconductors/VS-3EMH06-M3-5AT?qs=1FzmF4gO8okKC3sCTg2FQg%3D%3D

dioda 1N4150 - https://www.mouser.pl/ProductDetail/Vishay-Semiconductors/1N4150W-E3-08?qs=vP9d3Jd3b8abHYnKidD6uA%3D%3D

kondensator 250V https://www.mouser.pl/ProductDetail/TDK/CGA4J3X7T2E104K125AA?qs=NRhsANhppD%2FdPRESjzjMmQ%3D%3D

LED APT1608LSECK/J3-PRV - https://www.mouser.pl/ProductDetail/Kingbright/APT1608LSECK-J3-PRV?qs=6oMev5NRZMFBN%252BbFaEKqAQ%3D%3D

bezpiecznik MF-FSML100/8-2 - https://www.mouser.pl/ProductDetail/Bourns/MF-FSML100-8-2?qs=EBDBlbfErPzIwKpEUXHByQ%3D%3D

## Stack up

https://jlcpcb.com/impedance
![alt text](image-11.png)

## To Fix in V2.1

- galvanic insulation
- rotation of Nixie tubes and their orientation
- no 0-ohm resistors on tube lines
- 250 V capacitors – wrong footprint
- wrong connection on LDO enable ❗
- SS pin - set to 0.1uF
- mirrored tubes?
- ESP cant force enable on power
- current sense no 0 resistor - to werify !
- photoresistor on side - to much light form tubes
- tubes wrong angle

## Firmware (PlatformIO)

The firmware project is in `code/Nixie_Clock_V1_1`.

1. Copy `include/Private.example.h` to `include/Private.h` and set your Wi-Fi SSID and password. Keep `Private.h` local; it is excluded from publication.
2. Open the project in PlatformIO and select the `esp32s3_n16r2` environment.
3. For OTA updates, set `upload_port` in `platformio.ini` to the clock's IP address. For the first USB upload, use `upload_protocol = esptool` and select the serial port.
4. Open the clock's IP address in a browser to access the control panel.

The panel provides an on/off button for `170V_EN` on GPIO35. The firmware starts with EN LOW and reports the commanded EN state separately from PGOOD. The panel does not measure the 170 V output, and output capacitors can remain charged after switching EN off.

GPIO control requires the temporary UVLO-to-5 V connection to be removed and the enable resistor network to be corrected. For the proposed circuit, leave R17 unpopulated, fit R19 = 10 kOhm and R26 = 100 kOhm. Two 10 kOhm resistors in series (20 kOhm total) can replace R26 for prototype tests with the ESP32 powered at 3.3 V.
