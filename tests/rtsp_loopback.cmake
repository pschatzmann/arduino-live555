# Starts live555MediaServer on a generated 1s WAV file and fetches it with openRTSP.
file(MAKE_DIRECTORY ${WORKDIR})
set(wav ${WORKDIR}/test.wav)
# 8kHz 8bit mono PCM, 8000 samples
set(n 8000)
string(REPEAT "\\x80" ${n} data)
execute_process(COMMAND python3 -c "
import struct,sys
n=${n}
open(r'${wav}','wb').write(b'RIFF'+struct.pack('<I',36+n)+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,8000,8000,1,8)+b'data'+struct.pack('<I',n)+b'\\x80'*n)")
execute_process(COMMAND sh -c "cd ${WORKDIR} ; ${SERVER} >server.log 2>&1 & echo $! > ${WORKDIR}/server.pid")
execute_process(COMMAND sleep 1)
execute_process(COMMAND ${CLIENT} -d 2 rtsp://127.0.0.1:8554/test.wav
  WORKING_DIRECTORY ${WORKDIR} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 20)
file(READ ${WORKDIR}/server.pid pid)
string(STRIP "${pid}" pid)
execute_process(COMMAND kill ${pid})
file(GLOB got ${WORKDIR}/audio-*)
if(NOT rc EQUAL 0 OR NOT got)
  message(FATAL_ERROR "openRTSP failed (rc=${rc}): ${out} ${err}")
endif()
