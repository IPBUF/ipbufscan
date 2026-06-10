@echo off
set "VSCOMPILER=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.41.34120\bin\Hostx64\x64"
set "VSINCLUDE=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.41.34120\include"
set "VSLIB=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\14.41.34120\lib\x64"
set "WINDOWS_KIT_INCLUDE=C:\Program Files (x86)\Windows Kits\10\Include\10.0.22621.0"
set "WINDOWS_KIT_LIB=C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22621.0"
set "PATH=%VSCOMPILER%;%PATH%"
set INCLUDE=%VSINCLUDE%;%WINDOWS_KIT_INCLUDE%\ucrt;%WINDOWS_KIT_INCLUDE%\shared;%WINDOWS_KIT_INCLUDE%\um
set LIB=%VSLIB%;%WINDOWS_KIT_LIB%\ucrt\x64;%WINDOWS_KIT_LIB%\um\x64
cd /d C:\ipbufscan\src
if not exist "..\tmp" mkdir ..\tmp

set "CC=cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp"

echo Compiling all source files...
echo.

REM Core files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-conf.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-dedup.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-initadapter.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-listscan.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-ptrace.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-readrange.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-status.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ main-throttle.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ ipbufscan-app.c

REM Output files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ output.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-binary.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-certs.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-grepable.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-hostonly.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-html.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-json.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-mssql.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-mysql.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-ndjson.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-null.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-redis.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-sqlite.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-tcp-services.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-text.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-unicornscan.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ out-xml.c

REM Protocol files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-arp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-banner1.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-banout.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-coap.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-dns.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ftp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-http.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-icmp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-imap4.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-interactive.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-memcached.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-netbios.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ntlmssp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ntp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-oproto.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-pop3.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-sctp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-smb.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-smtp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-snmp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ssh.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ssl.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-ssl-test.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-tcp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-tcp-rdp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-tcp-telnet.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-udp.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-vnc.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-x509.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-zeroaccess.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ proto-preprocess.c

REM Input files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ in-binary.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ in-filter.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ in-report.c

REM Rawsock files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-getif.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-getip.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-getip6.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-getmac.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-getroute.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rawsock-pcapfile.c

REM MassIP files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ massip.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ massip-addr.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ massip-parse.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ massip-rangesv4.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ massip-rangesv6.c

REM Stack files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stack-arpv4.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stack-if.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stack-ndpv6.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stack-queue.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stack-src.c

REM Template files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ templ-pkt.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ templ-payloads.c

REM Crypto/Random files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ crypto-base64.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ crypto-blackrock2.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rand-blackrock.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rand-lcg.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rand-primegen.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ siphash24.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ syn-cookie.c

REM Utility files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ logger.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ pixie-backtrace.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ pixie-file.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ pixie-threads.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ pixie-timer.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ event-timeout.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ string_s.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ util-checksum.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ util-malloc.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ rte-ring.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ xring.c

REM Misc files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ misc-rstfilter.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ read-service-probes.c

REM Scripting files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ scripting.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ scripting-banner.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ scripting-ipbufscan.c

REM Vulncheck files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ vulncheck.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ vulncheck-heartbleed.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ vulncheck-ntp-monlist.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ vulncheck-sslv3.c

REM Smack/Aho-corasick files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ smack1.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ smackqueue.c

REM Stub files
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stub-lua.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stub-pcap.c
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ stub-pfring.c

REM Versioning
cl /c /EHsc /I.. /I..\vs10\include /DIPBUFSCAN /D_CRT_SECURE_NO_WARNINGS /DWIN32 /Fo..\tmp\ versioning.c

echo.
echo Linking...
cd /d C:\ipbufscan
if not exist "bin" mkdir bin
link /OUT:bin\ipbufscan.exe tmp\*.obj ws2_32.lib iphlpapi.lib
echo.
echo Build complete!
