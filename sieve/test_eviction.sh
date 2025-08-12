#!/bin/bash

run_experiment() {
  local SEED=$1
  local LOG_DIR=$2

  # 算法列表
  # ALGOS=(clock sieve lru lruwsr)
  ALGOS=(sieve)

  # PostgreSQL 路径设置
  PGDATA=/scratchNVM0//pgsql/data
  TEST_DB=test
  INIT_DUMP=test_init_backup.dump
  PGBENCH_READ=~/sieve/read.sql
  PGBENCH_WRITE=~/sieve/write.sql

  mkdir -p "$LOG_DIR"

  FIRST_ALGO_DURATION=600  # 单位：秒

  function set_eviction_algorithm() {
    local algo="$1"
    sed -i "s/^eviction_algorithm.*/eviction_algorithm = ${algo}/" "${PGDATA}/postgresql.conf"
  }

  function parse_transactions() {
    grep "number of transactions actually processed" "$1" | awk '{print $NF}'
  }

  transactions_of_first_test=0

  for (( i=0; i<${#ALGOS[@]}; i++ )); do
      algo="${ALGOS[$i]}"
      log_file="${LOG_DIR}/${algo}-k.log"

      echo "===================================================" | tee -a "$log_file"
      echo "algorithm: ${algo}" | tee -a "$log_file"
      echo "===================================================" | tee -a "$log_file"

      echo "[INFO] set eviction_algorithm = ${algo}" | tee -a "$log_file"
      set_eviction_algorithm "$algo"

      echo "[INFO] restart PostgreSQL ..." | tee -a "$log_file"
      pg_ctl -D "$PGDATA" -l ~/logfile restart
      if [ $? -ne 0 ]; then
        echo "[ERROR] PostgreSQL fail to restart" | tee -a "$log_file"
        exit 1
      fi

      echo "[INFO] drop database ${TEST_DB} if exists..." | tee -a "$log_file"
      dropdb --if-exists "$TEST_DB"
      echo "[INFO] create database ${TEST_DB}..." | tee -a "$log_file"
      createdb "$TEST_DB"
      pg_restore -d "$TEST_DB" "$INIT_DUMP"
      psql -d "$TEST_DB" -c "SELECT pg_stat_reset();"

      echo "[INFO] run pgbench ..." | tee -a "$log_file"
      if [ $i -eq 0 ]; then
          pgbench -f "${PGBENCH_READ}@1" \
                  -f "${PGBENCH_WRITE}@1" \
                  --random-seed=$SEED \
                  -T $FIRST_ALGO_DURATION \
                  "$TEST_DB" | tee -a "$log_file"

          transactions_of_first_test=$(parse_transactions "$log_file")
          echo "[INFO] the number of transactions: $transactions_of_first_test" | tee -a "$log_file"
      else
          pgbench -f "${PGBENCH_READ}@1" \
                  -f "${PGBENCH_WRITE}@1" \
                  --random-seed=$SEED \
                  -t "$transactions_of_first_test" \
                  "$TEST_DB" | tee -a "$log_file"
      fi

      echo "[INFO] (${algo}) pg_stat_database:" | tee -a "$log_file"
      psql -d "$TEST_DB" -c "SELECT blks_read, blks_hit, round(blks_hit*100.0/(blks_read+blks_hit), 2) AS hit_ratio_percent FROM pg_stat_database WHERE datname='${TEST_DB}';" | tee -a "$log_file"

      # ====== 提取平均延迟并计算总延迟 ======
      avg_latency=$(grep -m1 -E "latency average = [0-9.]+ ms" "$log_file" | awk '{print $4}' | tr -d 'ms')
      if [ -n "$avg_latency" ] && [ -n "$transactions_of_first_test" ]; then
        total_latency=$(echo "$avg_latency * $transactions_of_first_test" | bc)
        echo "${algo},${transactions_of_first_test},${avg_latency},${total_latency}" >> ~/total_latency_summary.txt
      else
        echo "[WARN] Failed to extract latency for ${algo}" >> ~/total_latency_summary.txt
      fi

      echo -e "[INFO] test finish: ${algo}\n" | tee -a "$log_file"
  done

  echo "All tests finished. Logs are in $LOG_DIR."
}


for ((run=1; run<=3; run++)); do
    SEED=$((1 + RANDOM % 32767))
    LOG_DIR=~/test_MS_SS_${run}
    echo "Starting experiment run ${run} with SEED=${SEED}, LOG_DIR=${LOG_DIR}"
    run_experiment $SEED $LOG_DIR
done

echo "All three experiment runs completed."

# ====== 输出并保存汇总结果 ======
# echo -e "\n========= Total Latency ========="

# awk -F',' '
# {
#     algo = $1
#     total = $4
#     results[algo] = (results[algo] == "") ? total : results[algo] "," total
# }
# END {
#     for (a in results) {
#         printf "%s: %s\n", a, results[a] >> "~/total_latency_grouped.txt"
#         printf "%s: %s\n", a, results[a]
#     }
# }
# ' ~/total_latency_summary.txt
