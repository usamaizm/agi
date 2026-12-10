#include "app_cli.h"
#include <stdio.h>
#include <string.h>
typedef struct { const char *path; const char *usage; const char *summary; AppCliAction action; } AppCliCommand;
static const AppCliCommand command_registry[] = {
 {"chat","agi chat","Start the interactive terminal interface.",APP_CLI_RUN},
 {"run","agi run --mode <terminal|reactor|autonomous>","Run the canonical runtime in an explicit mode.",APP_CLI_RUN},
 {"status","agi status","Show read-only application and runtime capabilities.",APP_CLI_STATUS},
 {"doctor","agi doctor","Report supported and unavailable runtime features.",APP_CLI_DOCTOR},
 {"version","agi version","Print the application version.",APP_CLI_VERSION},
 {"modules list","agi modules list","List modules compiled into this build.",APP_CLI_MODULES_LIST},
 {"modules count","agi modules count","Print the number of compiled module IDs.",APP_CLI_MODULES_COUNT},
 {"models list","agi models list","Show the active model provider (if any).",APP_CLI_MODELS_LIST},
 {"config show","agi config show","Show supported launch configuration.",APP_CLI_CONFIG_SHOW},
 {"config validate","agi config validate","Validate supported environment configuration.",APP_CLI_DOCTOR},
 {"integrations list","agi integrations list","Show integration support status.",APP_CLI_INTEGRATIONS_LIST},
 {"completion bash","agi completion bash","Print Bash shell completions.",APP_CLI_COMPLETION},
 {"completion zsh","agi completion zsh","Print Zsh shell completions.",APP_CLI_COMPLETION},
 {"completion fish","agi completion fish","Print Fish shell completions.",APP_CLI_COMPLETION}
};
static const size_t command_count=sizeof(command_registry)/sizeof(command_registry[0]);
const char *app_cli_runtime_mode_name(AppRuntimeMode mode) {
 switch(mode){case APP_RUNTIME_TERMINAL:return "terminal";case APP_RUNTIME_REACTOR:return "reactor";case APP_RUNTIME_AUTONOMOUS:return "autonomous";default:return "unknown";}
}
static int parse_mode(const char *v,AppRuntimeMode *m){
 if(!v||!m)return -1;
 if(strcmp(v,"terminal")==0)*m=APP_RUNTIME_TERMINAL;
 else if(strcmp(v,"reactor")==0)*m=APP_RUNTIME_REACTOR;
 else if(strcmp(v,"autonomous")==0)*m=APP_RUNTIME_AUTONOMOUS;
 else { return -1; }
    return 0;
}
static int fail(FILE *s,const char *m){if(s)fprintf(s,"[CLI] %s\n",m);return -1;}
static const AppCliCommand *find_command(const char *p){
 if (!p) return NULL;
    for (size_t i = 0; i < command_count; ++i) {
        if (strcmp(command_registry[i].path, p) == 0) return &command_registry[i];
    }
    return NULL;
}
static int parse_run_options(int argc,char *argv[],int first,AppCliRequest *r,FILE *err,int required){
 int selected=0;
 for(int i=first;i<argc;i++){
  const char *v=NULL;
  if(strcmp(argv[i],"--help")==0||strcmp(argv[i],"-h")==0){r->action=APP_CLI_HELP;snprintf(r->help_topic,sizeof(r->help_topic),"%s","run");return 0;}
  if(strcmp(argv[i],"--mode")==0){if(i+1>=argc)return fail(err,"--mode requires terminal, reactor, or autonomous.");v=argv[++i];}
  else if(strncmp(argv[i],"--mode=",7)==0)v=argv[i]+7;
  else return fail(err,"Unexpected run option. Use 'agi run --help'.");
  if(selected)return fail(err,"Specify --mode only once.");
  if (parse_mode(v, &r->mode) != 0) return fail(err, "Unknown mode. Choose terminal, reactor, or autonomous.");
        selected = 1;
 }
 if (required && !selected) return fail(err, "'agi run' requires an explicit --mode.");
    r->action = APP_CLI_RUN;
    return 0;
}
int app_cli_parse(int argc,char *argv[],AppCliRequest *r,FILE *err){
 if(!r||argc<1||!argv||!argv[0])return fail(err,"Invalid argument vector.");
 r->action=APP_CLI_RUN;r->mode=APP_RUNTIME_TERMINAL;r->help_topic[0]='\0';if(argc==1)return 0;
 if(strcmp(argv[1],"--help")==0||strcmp(argv[1],"-h")==0||strcmp(argv[1],"help")==0){
  if (argc > 4) return fail(err, "Usage: agi help [command [subcommand]].");
        r->action = APP_CLI_HELP;
  if(argc==4)snprintf(r->help_topic,sizeof(r->help_topic),"%s %s",argv[2],argv[3]);else if(argc==3)snprintf(r->help_topic,sizeof(r->help_topic),"%s",argv[2]);return 0;
 }
 if(strcmp(argv[1],"--version")==0||strcmp(argv[1],"-V")==0||strcmp(argv[1],"version")==0){if(argc!=2)return fail(err,"'version' takes no arguments.");r->action=APP_CLI_VERSION;return 0;}
 if(strcmp(argv[1],"--mode")==0||strncmp(argv[1],"--mode=",7)==0)return parse_run_options(argc,argv,1,r,err,1);
 if(strcmp(argv[1],"chat")==0){if(argc==2)return 0;if(argc==3&&(strcmp(argv[2],"--help")==0||strcmp(argv[2],"-h")==0)){r->action=APP_CLI_HELP;snprintf(r->help_topic,sizeof(r->help_topic),"%s","chat");return 0;}return fail(err,"'chat' takes no arguments; use 'agi run --mode ...' for runtime modes.");}
 if(strcmp(argv[1],"run")==0)return parse_run_options(argc,argv,2,r,err,1);
 char path[64];if(argc>=3){int n=snprintf(path,sizeof(path),"%s %s",argv[1],argv[2]);if(n<0||(size_t)n>=sizeof(path))return fail(err,"Command path is too long.");}else snprintf(path,sizeof(path),"%s",argv[1]);
 const AppCliCommand *cmd=find_command(path);
 if(cmd){
  if(argc!=(strchr(path,' ')?3:2))return fail(err,"Unexpected arguments for command.");
  r->action=cmd->action;if (cmd->action == APP_CLI_COMPLETION) snprintf(r->help_topic, sizeof(r->help_topic), "%s", argv[2]);
        return 0;
 }
 if(strcmp(argv[1],"start")==0&&argc==3&&strcmp(argv[2],"--background")==0)return fail(err,"Background service mode is not implemented; use 'agi run --mode reactor' in the foreground.");
 if(argc==3&&(strcmp(argv[2],"--help")==0||strcmp(argv[2],"-h")==0)){r->action=APP_CLI_HELP;snprintf(r->help_topic,sizeof(r->help_topic),"%s",argv[1]);return 0;}
 if(strcmp(argv[1],"modules")==0)return fail(err,"Supported commands: 'agi modules list' and 'agi modules count'. Module enable/disable management is not implemented.");
 if(strcmp(argv[1],"models")==0)return fail(err,"Supported command: 'agi models list'. Model download/catalog management is not implemented.");
 if(strcmp(argv[1],"config")==0)return fail(err,"Supported commands: 'agi config show' and 'agi config validate'. Configuration mutation is not implemented.");
 if(strcmp(argv[1],"integrations")==0)return fail(err,"Supported command: 'agi integrations list'. Integration lifecycle management is not implemented.");
 if(strcmp(argv[1],"completion")==0)return fail(err,"Usage: agi completion <bash|zsh|fish>.");
 return fail(err,"Unknown command. Run 'agi help' to see available commands.");
}
int app_cli_print_completion(FILE *s,const char *shell){
 if(!s||!shell)return -1;
 if(strcmp(shell,"bash")==0)fputs("_agi_complete() {\n  local cur=\"\${COMP_WORDS[COMP_CWORD]}\"\n  COMPREPLY=( $(compgen -W 'chat run help version status doctor modules models config integrations completion' -- \"$cur\") )\n}\ncomplete -F _agi_complete agi\n",s);
 else if(strcmp(shell,"zsh")==0)fputs("#compdef agi\n_arguments '1:command:(chat run help version status doctor modules models config integrations completion)' '2:subcommand:(list count show validate bash zsh fish)'\n",s);
 else if(strcmp(shell,"fish")==0)fputs("complete -c agi -f -n '__fish_use_subcommand' -a 'chat run help version status doctor modules models config integrations completion'\ncomplete -c agi -f -n '__fish_seen_subcommand_from modules' -a 'list count'\ncomplete -c agi -f -n '__fish_seen_subcommand_from config' -a 'show validate'\ncomplete -c agi -f -n '__fish_seen_subcommand_from completion' -a 'bash zsh fish'\n",s);
 else { return -1; }
    return ferror(s) ? -1 : 0;
}
void app_cli_print_help(FILE *s,const char *exe,const char *topic){
 if (!s) return;
 const char *p = exe && exe[0] ? exe : "agi";
 if(topic&&topic[0]){
  const AppCliCommand *cmd=find_command(topic);
  if(!cmd&&strcmp(topic,"chat")!=0&&strcmp(topic,"run")!=0){char path[64];snprintf(path,sizeof(path),"%s list",topic);cmd=find_command(path);if(!cmd&&strcmp(topic,"config")==0)cmd=find_command("config show");}
  if(!cmd&&strcmp(topic,"chat")!=0&&strcmp(topic,"run")!=0){fprintf(s,"No help available for '%s'.\n",topic);return;}
  if(strcmp(topic,"chat")==0)fprintf(s,"Usage: %s chat\nStart the interactive terminal interface.\n",p);
  else if(strcmp(topic,"run")==0)fprintf(s,"Usage: %s run --mode <terminal|reactor|autonomous>\nRun the canonical runtime in an explicit mode.\n",p);
  else fprintf(s,"Usage: %s %s\n%s\n",p,cmd->path,cmd->summary);
  return;
 }
 fprintf(s,"Usage: %s [command]\n       %s [--mode terminal|reactor|autonomous]\n\nCommands:\n",p,p);
 for(size_t i=0;i<command_count;i++)fprintf(s,"  %-32s %s\n",command_registry[i].usage+4,command_registry[i].summary);
 fprintf(s,"\n  help [command [subcommand]]  Show command help.\n  --help, -h                    Show this help.\n  --version, -V                 Print the application version.\n\nExamples:\n  %s chat\n  %s run --mode reactor\n  %s modules list\n  %s completion bash\n\nThe legacy -i and -a switches remain retired and are rejected.\n",p,p,p,p);
}
