# Rotating WS2812 persistence of vision (POV) clock [STM32C562RE]

The main story is told [here](https://github.com/ufnalski/rollercan_ws2812_pov_demo_c562re). The love message is replaced with readings from an [RTC](https://randomnerdtutorials.com/arduino-ds3231-real-time-clock/) to make it more professional :wink: Enjoy building your own POV clocks!

![RollerCAN WS2812B clock in action](/Assets/Images/ws2812b_pov_clock_in_action.jpg)

> [!IMPORTANT]
> An interrupt routine within an interrupt routine: HAL_TIM_CompareMatchCallback() is executed inside HAL_EXTI_TriggerCallback(). The priority of EXTI interrupt has to be lower than the one for the TIM/DMA interrupt to make it work.

# Missing files?
Don't worry. Just open the .ioc2 file in STM32CubeMX2 and hit the yellow button to generate the IDE project. Then open the project in STM32CubeIDE for Visual Studio Code and build it.

# Library
* [DS3231_for_STM32_HAL (ported to HAL2)](https://github.com/eepj/stm32-ds3231) (eepj, MIT license)

# The next step
Replace 1D LED strip with a 2D [LED matrix](https://sklep.msalamon.pl/produkt/matryca-64-diody-adresowalnye-led-rgb-ws2812-5v/) to get a holographic (3D) image.

# Further inspirations
* [Hollow Clock 4](https://www.instructables.com/Hollow-Clock-4/) (shiura, Instructables)
* [USB fan clock](https://www.youtube.com/results?search_query=usb+fan+clock) (YT)
* [Let's build a digital clock!](https://www.youtube.com/watch?v=3XDH-fZKnQk) (Ben Eater)

# Call to action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2026_dzien_otwarty_we/Dzien_Otwarty_WE_2026_Control_Engineering_for_Hobbyists.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), [Haase Industries](https://www.youtube.com/@h1tec), [Marcin Plaza](https://www.youtube.com/MarcinPlaza), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them! Promote [README-driven learning](http://ufnalski.edu.pl/proceedings/sene2025/Ufnalski_PE_formatted_SENE_2025.pdf).

> [!WARNING]
> STM32C5 series - do try it at home and build your own POV toys :grey_exclamation:

230 challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned!

0xBU
