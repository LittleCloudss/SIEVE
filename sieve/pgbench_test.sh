#!/bin/bash

##############################################################################
# Configuration
##############################################################################
DATABASE_NAME="test"
RUN_TIMES=5
SCALE=1000
RESULT_LOG="lruwsr_result.log"

##############################################################################
# Main Test Loop
##############################################################################
# Clear (or create) the result log file
> "$RESULT_LOG"

for i in $(seq 1 "$RUN_TIMES"); do
  echo "==============================================" | tee -a "$RESULT_LOG"
  echo "Starting test #$i: $(date)" | tee -a "$RESULT_LOG"

  # 1) Restart PostgreSQL to clear shared buffers
  echo "Restarting PostgreSQL..." | tee -a "$RESULT_LOG"
  pg_ctl -D $PGDATA -l ~/logfile restart -w>> "$RESULT_LOG" 2>&1

  # 2) Re-initialize the database WITHOUT logging its output
  echo "Re-initializing the database (scale=$SCALE)..." | tee -a "$RESULT_LOG"
  pgbench -i -s "$SCALE" "$DATABASE_NAME" >/dev/null 2>&1

  # 3) Reset database statistics
  echo "Resetting database statistics..." | tee -a "$RESULT_LOG"
  psql -d "$DATABASE_NAME" -c "SELECT pg_stat_reset();" >> "$RESULT_LOG" 2>&1

  # 4) Run the pgbench workload
  echo "Running pgbench with scripts read.sql@1 and write.sql@1 for 600 seconds..." | tee -a "$RESULT_LOG"
  pgbench -f ~/sieve/read.sql@1 -f ~/sieve/write.sql@1 -T 600 "$DATABASE_NAME" | tee -a "$RESULT_LOG"

  # 5) Retrieve and log cache hit statistics
  echo "Collecting cache hit statistics..." | tee -a "$RESULT_LOG"
  HIT_STATS=$(psql -d "$DATABASE_NAME" -t -c "
    SELECT sum(blks_hit) AS total_blks_hit,
           sum(blks_read) AS total_blks_read,
           to_char(
             sum(blks_hit)*1.0 / NULLIF(sum(blks_hit+blks_read), 0),
             'FM999.9999'
           ) AS hit_ratio
      FROM pg_stat_database
     WHERE datname = '$DATABASE_NAME';
  ")

  echo "Cache hit stats (blks_hit | blks_read | hit_ratio): $HIT_STATS" | tee -a "$RESULT_LOG"

  echo "Test #$i finished: $(date)" | tee -a "$RESULT_LOG"
done

echo "All tests completed! Results are in $RESULT_LOG."
