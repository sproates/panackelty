#!/bin/sh
set -eu
work=$1
port=$2
mkdir -p "$work"
for mode in bounded stream continuous; do
call='result = await tcp.serve_bounded("127.0.0.1", PORT, @reply, tcp.TcpServerLimits(2,2,32768,32768,time.seconds(3),time.seconds(10),time.seconds(1))); match result { Ok(reports) => expect(reports == [Ok(()),Ok(())]), Error(_) => expect(false) }'
if [ "$mode" = stream ]; then
  call='result = await tcp.serve_stream("127.0.0.1",PORT,@worker,64,tcp.TcpServerLimits(1,1,256,256,time.seconds(3),time.seconds(10),time.seconds(1))); match result { Ok(reports) => expect(reports == [Ok(())]), Error(_) => expect(false) }'
elif [ "$mode" = continuous ]; then
  call='result = await tcp.serve("127.0.0.1",PORT,@worker,64,tcp.TcpServiceLimits(1,256,256,time.seconds(3),time.seconds(1)),@ready); match result { Ok(summary) => expect(summary.accepted == 1 && summary.succeeded == 1), Error(_) => expect(false) }'
fi

  awk -v call="$call" -v port="$port" '{
    if (index($0,"SERVER_CALL")) $0 = "async main(): Unit { " call "; () }"
    gsub(/PORT/,port); print
  }' tests/fixtures/stdlib/tcp_server/template.panack > "$work/$mode.panack"
done
