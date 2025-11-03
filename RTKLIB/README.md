# Modified RTKLIB version for Geomon
This is a minimal portion of RTKLIB, modified to fit the project.

This version is based on the following commit (demo5) :
https://github.com/rtklibexplorer/RTKLIB/tree/8991db3f7b00a332cf30940c3ff55754063d93cf

For documentation or if more files from RTKLIB are needed, refer to the original commit.
## Main Modifications
- convbin and rnx2rtkp now have a -leaps option which allows for using a custom leap seconds file.
- Galileo requires less navigation words to generate navigation data
## How to compile
To get the binaries for convbin and rnx2rtkp for the BBB, you have to move the entire RTKLIB folder to the BBB.
Once that is done, navigate to the convbin/gcc or rnx2rtkp/gcc folder and run make.
You can remove everything and keep just the binaries. 
To get the windows executables for PYTHON_POST_PROCESSING, you will need Microsoft Visual Studio.
Once you have that, you can navigate to app/convbin/msc or app/rnx2rtkp/msc and open the .sln file, build on Visual Studio and it should create a .exe file !
When changing the binaries for the project, please update all binaries and executables in order to stay consistent.

# License
The RTKLIB software package is distributed under the following BSD 2-clause
license (http://opensource.org/licenses/BSD-2-Clause) and additional two
exclusive clauses. Users are permitted to develop, produce or sell their own
non-commercial or commercial products utilizing, linking or including RTKLIB as
long as they comply with the license.

Copyright (c) 2007-2013, T. Takasu, All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

- Redistributions of source code must retain the above copyright notice, this
  list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright notice, this
  list of conditions and the following disclaimer in the documentation and/or
  other materials provided with the distribution.

- The software package includes some companion executive binaries or shared
  libraries necessary to execute APs on Windows. These licenses succeed to the
  original ones of these software. 

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

Notes:
Previous versions of RTKLIB until ver. 2.4.1 had been distributed under GPLv3
(http://www.gnu.org/licenses/gpl-3.0.en.html) license.
