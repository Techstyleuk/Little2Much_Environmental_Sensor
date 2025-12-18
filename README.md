In August of 2025, The Skipper of Little 2 Much - Rob, crewed on Apres for Louie's last Regatta and before the race I was showing Art and Rob a new page with some extra weather data, part of this was a 12hr running barometric pressure and the current Pressure.  Rob said he would like that sort of info on Little Too Much, so I said I would build him one.  I already had all the components I needed and would just need a the cable and case, which I would have 3D printed

We talk about DIY Electronics a lot on my channel but this example shows it is easy to add a sensor to an existing NMEA2000/SeatalkNG system for a small amount of money.  In this case it was an environmental sensor but the reality is this could have been anything - tank level, engine functions, battery monitoring - really anything.
 
SV Après is a 1996 Hunter 336 Captained and Maintained by Jason and usually sailing out of Milwaukee's South Shore Yacht Club in Lake Michigan, one of the US's Great Lakes.  The filming is done via GoPro's, DJI Mavic drone and iPhone and spliced together a bit hap hazardly.
 
Watch the Video: https://youtu.be/3QQEC5d9Hj4
 
Here are links to the products I used - most are Amazon affiliate links, which means I get a little commission and it cost you nothing
 • Firebeetle 2 ESP32-E - https://www.dfrobot.com/product-2231.html
 • Buck converter - https://amzn.to/4p2BexV
 • Waveshare BME280 environmental sensor - https://amzn.to/3QGxQcd
 • ElectroCookie Prototype PCB Solderable Breadboard - https://amzn.to/49gtHXi
 • Waveshare SN65HVD230 CAN Board - https://amzn.to/4oUsmKr
  
Here is a link to the SensESP documentation: https://signalk.org/SensESP/pages/getting_started/
And here is a link to the SensESP project template that you would need, before replacing the main.cpp and platform.io from my repository: https://github.com/SensESP/SensESP-project-template
