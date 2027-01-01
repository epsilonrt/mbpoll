# bash completion for mbpollctl

_mbpollctl()
{
  local cur=${COMP_WORDS[COMP_CWORD]} prev=${COMP_WORDS[COMP_CWORD-1]} command=${COMP_WORDS[1]} words='' type
  COMPREPLY=()

  if [[ $COMP_CWORD == 1 ]]; then
    COMPREPLY=( $(compgen -W 'list status read write config restart stop log -h -V -w --help --version --warranty' -- "$cur") )
    return
  fi
  if [[ $COMP_CWORD == 2 && $cur != -* && $command != list ]]; then
    words=$(mbpollctl list 2>/dev/null | cut -d' ' -f1)
    COMPREPLY=( $(compgen -W "$words" -- "$cur") )
    return
  fi
  case $command:$prev in
    read:-t|read:--type|write:-t|write:--type)
      words='0 1'
      for type in 3 4; do
        words+=" $type $type:int16 $type:hex $type:int $type:float $type:int64 $type:uint64 $type:double"
        [[ $command == write ]] || words+=" $type:string"
      done
      # The colon separates the words of bash: only what follows it is replaced
      if declare -F __ltrim_colon_completions > /dev/null; then
        COMPREPLY=( $(compgen -W "$words" -- "$cur") )
        __ltrim_colon_completions "$cur"
        return
      fi
      ;;
    config:-l|config:--load)
      COMPREPLY=( $(compgen -f -- "$cur") )
      return ;;
    *)
      [[ $cur == -* ]] || return
      case $command in
        read) words='-a -r -c -t -B -0 --slave --reference --count --type --big-endian --pdu' ;;
        write) words='-a -r -t -B -0 --slave --reference --type --big-endian --pdu' ;;
        config) words='-l -s -S --load --set --save' ;;
        log) words='-f --follow' ;;
      esac
      words+=' -h -V -w --help --version --warranty'
      ;;
  esac
  COMPREPLY=( $(compgen -W "$words" -- "$cur") )
}

complete -F _mbpollctl mbpollctl
