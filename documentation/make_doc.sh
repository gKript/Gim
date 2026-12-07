#!/bin/sh

cp ../gim_gkfp/gkfp.cc .

# version shown in the pages: GIM_VERSION of include/gim_version.h
GIM_DOC_VERSION=$(sed -n 's/^[[:space:]]*#define[[:space:]]*GIM_VERSION[[:space:]]*"\([^"]*\)".*/\1/p' ../include/gim_version.h)
export GIM_DOC_VERSION

doxygen

cp gkript_logo_site.png html/

cp *.conf html/
cp *.gkk html/
cp *.cc html/

#sudo rsync -av html/ /var/www/html

echo "Documentation done !"


