//
// The contents of this file are subject to the Mozilla Public License
// Version 1.0 (the "License"); you may not use this file except in
// compliance with the License. You may obtain a copy of the License
// at http://www.mozilla.org/MPL/
// 
// Software distributed under the License is distributed on an "AS IS"
// basis, WITHOUT WARRANTY OF ANY KIND, either express or implied. See
// the License for the specific language governing rights and
// limitations under the License.
//
// This software was developed as part of the legOS project.
//
// Contributor: Pat Welch (legOS@mousebrains.com)

#ifndef _Battery_H_
#define _Battery_H_

#include <sys/battery.h>

// This class deals with the battery sensor.
// The methods include:
// int get() returns the battery reading, sees get_battery_mv for details

class Battery {
public:
  static int get() {return get_battery_mv();}
};

#endif // _Battery_H_
