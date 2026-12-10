# Keyboard Repeater

This is a simple arduino uno project which allow an Arduino Uno R3 to emulate a keyboard and continually type a string.

## Overview

The user is able to set a string as a variable in the code. Once loaded the Arduino Uno R3 can be plugged into a computer. Every N seconds the ardunio will send out the keyboard keystrokes for the string followed by the enter button. The time between keystrokes is random between 100ms and 200ms. The time between entries is set by a variable in minutes and is also randomly adjusted each cycle by +/- X seconds.