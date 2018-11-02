#!/bin/sh
#
# If not stated otherwise in this file or this component's Licenses.txt file the
# following copyright and licenses apply:
#
# Copyright 2016 RDK Management
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

mkdir -p /opt/QT/tmp

export FONTCONFIG_FILE=/etc/fonts/fonts.conf
export FONTCONFIG_PATH=/etc/fonts
export GST_PLUGIN_PATH=/lib/gstreamer-1.0:/usr/local/lib/gstreamer-1.0:/mnt/nfs/gstreamer-plugins
export LD_LIBRARY_PATH=:/opt/hold:/lib:/usr/local/qt/lib:/usr/local/lib:/mnt/nfs/bin/target-snmp/lib:/usr/local/lib/gstreamer-1.0/
export QTWEBKIT_PLUGIN_PATH=/usr/local/netscape/plugins
export QT_QPA_PLATFORM=eglfs
export QWS_CACHE_HOME=/opt/QT/cache
export QWS_DATA_HOME=/opt/QT/home
export QWS_TMP_PATH=/opt/QT/tmp
export SSL_CERT_FILE=/etc/ssl/certs/ca-certificates.crt
export XDG_CONFIG_HOME=/opt/.config
export XDG_RUNTIME_DIR=/tmp/

url='http://www.example.com'

if [ -n "$1" ]; then
    url="$1"
fi

systemctl stop lxc xre-receiver

killall westeros rdkbrowser WPEWebProcess WPENetworkProcess
trap 'killall westeros rdkbrowser WPEWebProcess WPENetworkProcess' EXIT

/usr/bin/time rdkbrowser -platform eglfs -qws -mousecursor2 "--path=$url"
