# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-src")
  file(MAKE_DIRECTORY "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-src")
endif()
file(MAKE_DIRECTORY
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-build"
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix"
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/tmp"
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/src/stm32f4xx_hal_driver-populate-stamp"
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/src"
  "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/src/stm32f4xx_hal_driver-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/src/stm32f4xx_hal_driver-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/mouns/Master_Studium/Automated_Testing_Embedded/Weather_Station_Augsburg/build-target/_deps/stm32f4xx_hal_driver-subbuild/stm32f4xx_hal_driver-populate-prefix/src/stm32f4xx_hal_driver-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
