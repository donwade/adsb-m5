#!/bin/bash
function fudge
{
    export GPS_LAT=$(eval echo \$${1}_LAT)
    export GPS_LNG=$(eval echo \$${1}_LNG)
    export GPS_NAME="$(eval echo \$${1}_NAME)"
    export GPS_ALT=$(eval echo \$${1}_ALT)

    RED "setting GPS for $GPS_NAME ${GPS_LAT}x${GPS_LNG} @$GPS_ALT ft"
    sleep 1
}

YYZ_LAT=43.675935
YYZ_LNG=-79.629421
YYZ_ALT=374
YYZ_NAME="Toronto_Pearson"

YOW_LAT=45.322498
YOW_LNG=-75.669197
YOW_ALT=569
YOW_NAME="Ottawa_Macdonald"

#chicago ohare
ORD_LAT=41.9786
ORD_LNG=-87.9048
ORD_ALT=680
ORD_NAME="Chicago_O'hare"

#laguardia
LGA_LAT=40.777199
LGA_LNG=-73.872597
LGA_ALT=21
LGA_NAME="LaGuardia"

#newark
EWR_LAT=40.6894
EWR_LNG=-74.170545
EWR_ALT=18
EWR_NAME="NewWark_Liberty"

JFK_LAT=40.639447
JFK_LNG=-73.779317
JFK_ALT=13
JFK_NAME="John_F._Kennedy"

# washington dulles_airport
IAD_LAT=38.9445
IAD_LNG=-77.455803
IAD_ALT=312
IAD_NAME="Washington_Dulles"

# ronald regan airport.
DCA_LAT=38.8521
DCA_LNG=-77.037697
DCA_ALT=15
DCA_NAME="Ronald_Regan"

LAX_LAT=33.942501
LAX_LNG=-118.407997
LAX_ALT=125
LAX_NAME="LAX"

BASE_GPS=LAX

fudge $BASE_GPS

