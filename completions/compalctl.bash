_compalctl()
{
    local cur prev command subcommand
    COMPREPLY=()
    cur=${COMP_WORDS[COMP_CWORD]}
    prev=${COMP_WORDS[COMP_CWORD - 1]}

    if [[ $prev == "--config" ]]; then
        compopt -o filenames
        COMPREPLY=($(compgen -f -- "$cur"))
        return
    fi

    if [[ $cur == --* ]]; then
        COMPREPLY=($(compgen -W "--config --json --read-only --version --help" -- "$cur"))
        return
    fi

    command=
    for ((index = 1; index < COMP_CWORD; index++)); do
        case ${COMP_WORDS[index]} in
        --config)
            ((index++))
            ;;
        --json|--help)
            ;;
        *)
            command=${COMP_WORDS[index]}
            break
            ;;
        esac
    done

    case $command in
    "")
        COMPREPLY=($(compgen -W "dhcp wlan router reboot" -- "$cur"))
        ;;
    dhcp)
        subcommand=
        for ((index = 1; index < COMP_CWORD; index++)); do
            if [[ ${COMP_WORDS[index]} == static ]]; then
                subcommand=static
                break
            fi
        done
        if [[ $subcommand == static ]]; then
            COMPREPLY=($(compgen -W "list add delete" -- "$cur"))
        else
            COMPREPLY=($(compgen -W "static" -- "$cur"))
        fi
        ;;
    wlan)
        subcommand=${COMP_WORDS[COMP_CWORD - 1]}
        case $subcommand in
        security)
            COMPREPLY=($(compgen -W "status show-passwords set-password" -- "$cur"))
            ;;
        guest)
            COMPREPLY=($(compgen -W "status enable disable set-password" -- "$cur"))
            ;;
        wps)
            COMPREPLY=($(compgen -W "status enable disable" -- "$cur"))
            ;;
        client)
            COMPREPLY=($(compgen -W "list" -- "$cur"))
            ;;
        *)
            COMPREPLY=($(compgen -W "status security guest clients client wps" -- "$cur"))
            ;;
        esac
        ;;
    router)
        COMPREPLY=($(compgen -W "status health" -- "$cur"))
        ;;
    reboot)
        COMPREPLY=()
        ;;
    esac
}

complete -F _compalctl compalctl
