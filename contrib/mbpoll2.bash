# bash completion for mbpoll2

_mbpoll2()
{
  local cur=${COMP_WORDS[COMP_CWORD]} prev=${COMP_WORDS[COMP_CWORD-1]} words='' type
  COMPREPLY=()

  case $prev in
    -m|--mode) words='rtu tcp' ;;
    -d|--databits) words='8' ;;
    -s|--stopbits) words='1 2' ;;
    -P|--parity) words='none even odd' ;;
    --log-level) words='error warning info debug' ;;
    -t|--type)
      words='0 1'
      for type in 3 4; do
        words+=" $type $type:int16 $type:hex $type:string $type:int $type:float"
        words+=" $type:int64 $type:uint64 $type:double"
      done
      # The colon separates the words of bash: only what follows it is replaced
      if declare -F __ltrim_colon_completions > /dev/null; then
        COMPREPLY=( $(compgen -W "$words" -- "$cur") )
        __ltrim_colon_completions "$cur"
        return
      fi
      ;;
    -a|--slave|-r|--reference|-c|--count|-N|--polls|-l|--poll-rate|-o|--timeout|-p|--port|\
    -b|--baudrate)
      return ;;
    *)
      [[ $cur == -* ]] || return
      words='-m -a -r -c -t -B -u -0 -W -1 -N -l -o -q -x -Q -X -p -b -d -s -P -R -F -v -S -G -f
        -h -V -w
        --mode --slave --reference --count --type --big-endian --report-id --pdu --write-multiple
        --once --polls --poll-rate --timeout --quiet --hex-reference --max-slave --broadcast-reply
        --port --baudrate --databits --stopbits --parity --rts-after --rts-sending --verbose
        --server --router --foreground --log-file --log-level --help --version --warranty'
      ;;
  esac
  COMPREPLY=( $(compgen -W "$words" -- "$cur") )
}

# default: the serial ports, and the other files
complete -o default -F _mbpoll2 mbpoll2
