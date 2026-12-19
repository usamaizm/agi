/* Dummy-handler tranche 11: ipc-cluster handlers (ipc, ports,
 * pipe, pipes, pipeline, pipelines). Pins each handler's
 * contract: accepted signal records exactly the producer-
 * reported state; unknown type, malformed/truncated payload,
 * nonzero padding, empty or over-long names, duplicates,
 * negative endpoints, invalid type/stage counts, and full
 * tables are rejected (-1) with state untouched — fail-closed,
 * never absorbed. Nothing is fabricated: no traffic, delivery,
 * execution, throughput, truncation, overwrite of undelivered
 * bytes, or invented activity time, and ticking drifts
 * nothing. */

#include "ipc.h"
#include "ports.h"
#include "pipe.h"
#include "pipes.h"
#include "pipeline.h"
#include "pipelines.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* ipc: channel created exactly, sends nothing; duplicate,
     * padding, invalid type, negative endpoint, negative
     * timestamp, truncated, and wrong-type reject untouched.
     * Explicit send/receive move exact bytes, never truncate
     * or overwrite undelivered payloads. */
    IPCState* ipc = ipc_module_state();
    ipc_init(ipc);
    assert(ipc->channel_count == 10);
    assert(ipc->last_ipc_activity == 0);
    IpcChannelMsg ch = {0};
    strcpy(ch.name, "test_channel");
    ch.type = IPC_TYPE_PIPE;
    ch.source = 7;
    ch.destination = 8;
    ch.timestamp = 12345;
    Message m = binary_msg(MSG_NOTIFY, &ch, sizeof(ch));
    assert(ipc_handle_message(&m) == 0);
    assert(ipc->channel_count == 11);
    assert(strcmp(ipc->channels[10].name, "test_channel") == 0);
    assert(ipc->channels[10].type == IPC_TYPE_PIPE);
    assert(ipc->channels[10].source == 7);
    assert(ipc->channels[10].destination == 8);
    assert(ipc->channels[10].active == 1);
    assert(ipc->channels[10].last_used == 12345);
    assert(ipc->channels[10].message_count == 0);
    assert(ipc->channels[10].pending_size == 0);
    assert(ipc->last_ipc_activity == 0);
    assert(ipc_handle_message(&m) == -1); /* duplicate */
    IpcChannelMsg bad = ch;
    strcpy(bad.name, "other");
    bad.name[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &bad, sizeof(bad));
    assert(ipc_handle_message(&m) == -1);
    bad = ch; strcpy(bad.name, "other"); bad.type = 3;
    m = binary_msg(MSG_NOTIFY, &bad, sizeof(bad));
    assert(ipc_handle_message(&m) == -1);
    bad = ch; strcpy(bad.name, "other"); bad.source = -1;
    m = binary_msg(MSG_NOTIFY, &bad, sizeof(bad));
    assert(ipc_handle_message(&m) == -1);
    bad = ch; strcpy(bad.name, "other"); bad.timestamp = -1;
    m = binary_msg(MSG_NOTIFY, &bad, sizeof(bad));
    assert(ipc_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &ch, sizeof(ch) - 1);
    assert(ipc_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &ch, sizeof(ch));
    assert(ipc_handle_message(&m) == -1);
    assert(ipc_handle_message(NULL) == -1);
    assert(ipc->channel_count == 11);
    char buf[300];
    memset(buf, 'a', sizeof(buf));
    assert(ipc_send(ipc, "test_channel", buf, 257) == -1);
    assert(ipc_send(ipc, "nope", "hi", 2) == -1);
    assert(ipc_send(ipc, "test_channel", "hello", 5) == 5);
    assert(ipc->channels[10].message_count == 1);
    assert(ipc->channels[10].pending_size == 5);
    assert(ipc_send(ipc, "test_channel", "again", 5) == -1);
    char out[16] = {0};
    assert(ipc_receive(ipc, "test_channel", out, 2) == 2);
    assert(memcmp(out, "he", 2) == 0);
    assert(ipc->channels[10].pending_size == 3);
    assert(ipc_receive(ipc, "test_channel", out, sizeof(out)) == 3);
    assert(memcmp(out, "llo", 3) == 0);
    assert(ipc_receive(ipc, "test_channel", out, sizeof(out)) == -1);
    assert(ipc_create_channel(ipc, "test_channel", IPC_TYPE_PORT, 0, 1) == -1);
    assert(ipc_create_channel(ipc, "12345678901234567890123456789012",
                              IPC_TYPE_PORT, 0, 1) == -1);
    assert(ipc_route(ipc, "io", "lang", "x", 1) == 1);
    assert(ipc_route(ipc, "io", "nowhere", "x", 1) == -1);

    /* ports: registered exactly, sends nothing; duplicate,
     * padding, negative timestamp, truncated, wrong-type
     * reject. Explicit send/broadcast queue verbatim, oversize
     * rejects, full queue rejects, activity only on send. */
    PortsState* ports = ports_module_state();
    ports_init(ports);
    assert(ports->port_count == 31);
    assert(ports->last_activity == 0);
    PortsRegisterMsg reg = {0};
    strcpy(reg.name, "test_port");
    reg.timestamp = 999;
    m = binary_msg(MSG_NOTIFY, &reg, sizeof(reg));
    assert(ports_handle_message(&m) == 0);
    assert(ports->port_count == 32);
    assert(ports->ports[31].port_id == 31);
    assert(ports->ports[31].created == 999);
    assert(ports->ports[31].message_count == 0);
    assert(ports->last_activity == 0);
    assert(ports_handle_message(&m) == -1); /* duplicate/full */
    PortsRegisterMsg badreg = reg;
    strcpy(badreg.name, "another");
    badreg.timestamp = -5;
    m = binary_msg(MSG_NOTIFY, &badreg, sizeof(badreg));
    assert(ports_handle_message(&m) == -1);
    m = binary_msg(MSG_BROADCAST, &reg, sizeof(reg));
    assert(ports_handle_message(&m) == -1);
    assert(ports->port_count == 32);
    assert(ports_send_to(ports, "goal", "test_port", buf, 129) == -1);
    assert(ports_send_to(ports, "goal", "test_port", "ping", 4) == 4);
    assert(ports->ports[31].message_count == 1);
    assert(ports->ports[31].slot_sizes[0] == 4);
    assert(memcmp(ports->ports[31].slots[0], "ping", 4) == 0);
    assert(ports->last_activity != 0);
    assert(ports_broadcast(ports, "goal", buf, 200) == 0);
    assert(ports_unregister(ports, "test_port") == 0);
    assert(ports_unregister(ports, "test_port") == -1);
    assert(ports_send_to(ports, "goal", "test_port", "x", 1) == -1);
    assert(ports_register(ports, "goal") == -1);

    /* pipe: appended empty exactly; negative endpoint,
     * truncated, wrong-type, and full reject. Explicit write
     * is all-or-nothing; read returns only written bytes. */
    PipeManagerState* pipe = pipes_module_state();
    pipes_init(pipe);
    assert(pipe->pipe_count == 4);
    assert(pipe->last_activity == 0);
    PipeCreateMsg pc = {0};
    pc.source_port = 3;
    pc.dest_port = 4;
    m = binary_msg(MSG_NOTIFY, &pc, sizeof(pc));
    assert(pipe_handle_message(&m) == 0);
    assert(pipe->pipe_count == 5);
    assert(pipe->pipes[4].source_port == 3);
    assert(pipe->pipes[4].dest_port == 4);
    assert(pipe->pipes[4].count == 0);
    assert(pipe->pipes[4].active == 1);
    pc.source_port = -1;
    m = binary_msg(MSG_NOTIFY, &pc, sizeof(pc));
    assert(pipe_handle_message(&m) == -1);
    pc.source_port = 3;
    m = binary_msg(MSG_NOTIFY, &pc, sizeof(pc) - 1);
    assert(pipe_handle_message(&m) == -1);
    m = binary_msg(MSG_TIMER, &pc, sizeof(pc));
    assert(pipe_handle_message(&m) == -1);
    assert(pipe->pipe_count == 5);
    Pipe* p4 = &pipe->pipes[4];
    assert(pipe_write(p4, buf, 65) == -1);
    assert(p4->count == 0);
    assert(pipe_write(p4, "abc", 3) == 3);
    assert(pipe_write(p4, buf, 62) == -1); /* would truncate */
    assert(p4->count == 3);
    assert(pipe_read(p4, out, sizeof(out)) == 3);
    assert(memcmp(out, "abc", 3) == 0);
    assert(pipe_read(p4, out, sizeof(out)) == -1);
    Pipe dead;
    pipe_init(&dead, -1, 2);
    assert(dead.active == 0);
    assert(pipe_write(&dead, "x", 1) == -1);
    pc.source_port = 1; pc.dest_port = 2;
    m = binary_msg(MSG_NOTIFY, &pc, sizeof(pc));
    assert(pipe_handle_message(&m) == 0);
    assert(pipe_handle_message(&m) == 0);
    assert(pipe_handle_message(&m) == 0);
    assert(pipe->pipe_count == MAX_PIPE_INSTANCES);
    assert(pipe_handle_message(&m) == -1); /* full */

    /* pipes: connected exactly, sends nothing; duplicate,
     * padding, negative endpoint, wrong-type reject. Explicit
     * send/receive move exact bytes; no discarded-payload
     * size claims, truncation, or overwrite. */
    PipesState* pipes = pipes_connection_state();
    pipes_connection_init(pipes);
    assert(pipes->connection_count == 8);
    assert(pipes->last_activity == 0);
    PipesConnectMsg conn = {0};
    strcpy(conn.name, "test_pipe");
    conn.source_port = 5;
    conn.dest_port = 6;
    m = binary_msg(MSG_NOTIFY, &conn, sizeof(conn));
    assert(pipes_handle_message(&m) == 0);
    assert(pipes->connection_count == 9);
    assert(pipes->connections[8].current_size == 0);
    assert(pipes->last_activity == 0);
    assert(pipes_handle_message(&m) == -1); /* duplicate */
    PipesConnectMsg badconn = conn;
    strcpy(badconn.name, "other_pipe");
    badconn.dest_port = -2;
    m = binary_msg(MSG_NOTIFY, &badconn, sizeof(badconn));
    assert(pipes_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &conn, sizeof(conn));
    assert(pipes_handle_message(&m) == -1);
    assert(pipes->connection_count == 9);
    assert(pipes_receive(pipes, "test_pipe", out, sizeof(out)) == -1);
    assert(pipes_send(pipes, "test_pipe", buf, 257) == -1);
    assert(pipes_send(pipes, "test_pipe", "data!", 5) == 5);
    assert(pipes_send(pipes, "test_pipe", "more", 4) == -1);
    assert(pipes_receive(pipes, "test_pipe", out, 2) == 2);
    assert(memcmp(out, "da", 2) == 0);
    assert(pipes_receive(pipes, "test_pipe", out, sizeof(out)) == 3);
    assert(memcmp(out, "ta!", 3) == 0);
    assert(pipes_disconnect(pipes, "test_pipe") == 0);
    assert(pipes_disconnect(pipes, "test_pipe") == -1);
    assert(pipes_send(pipes, "test_pipe", "x", 1) == -1);

    /* pipeline: recorded exactly, executes nothing; invalid
     * stage count, negative stage, nonzero padding, truncated,
     * wrong-type, and full reject. Execution refused with
     * throughput unmeasured; ticking drifts nothing. */
    PipelineState* pipeline = pipeline_module_state();
    pipeline_init(pipeline);
    assert(pipeline->pipeline_count == 3);
    assert(pipeline->last_execution == 0);
    PipelineCreateMsg pl = {0};
    pl.stage_modules[0] = 1;
    pl.stage_modules[1] = 2;
    pl.stage_count = 2;
    m = binary_msg(MSG_NOTIFY, &pl, sizeof(pl));
    assert(pipeline_handle_message(&m) == 0);
    assert(pipeline->pipeline_count == 4);
    assert(pipeline->pipelines[3].stage_count == 2);
    assert(pipeline->pipelines[3].stage_modules[0] == 1);
    assert(pipeline->pipelines[3].stage_modules[1] == 2);
    assert(pipeline->pipelines[3].throughput == 0.0f);
    assert(pipeline_handle_message(&m) == -1); /* full */
    PipelineState local_pl;
    pipeline_init(&local_pl);
    int stages[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    pipeline_create(&local_pl, stages, 9); /* would truncate */
    assert(local_pl.pipeline_count == 3);
    int neg[] = {1, -1};
    pipeline_create(&local_pl, neg, 2);
    assert(local_pl.pipeline_count == 3);
    assert(pipeline_execute(&local_pl, 0) == -1);
    assert(pipeline_execute(&local_pl, 99) == -1);
    assert(local_pl.pipelines[0].throughput == 0.0f);
    assert(local_pl.last_execution == 0);
    PipelineCreateMsg badpl = {0};
    badpl.stage_count = 0;
    m = binary_msg(MSG_NOTIFY, &badpl, sizeof(badpl));
    assert(pipeline_handle_message(&m) == -1);
    badpl.stage_count = 1;
    badpl.stage_modules[0] = 1;
    badpl.stage_modules[3] = 9; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &badpl, sizeof(badpl));
    assert(pipeline_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &pl, sizeof(pl) - 1);
    assert(pipeline_handle_message(&m) == -1);

    /* pipelines: recorded exactly, executes nothing; duplicate,
     * padding, invalid stage count, negative stage, wrong-type
     * reject. Execution refused; explicit rotate is exact;
     * ticking neither rotates nor executes. */
    PipelinesState* pipelines = pipelines_module_state();
    pipelines_init(pipelines);
    assert(pipelines->chain_count == 5);
    assert(pipelines->last_rotation == 0);
    PipelinesCreateMsg chain = {0};
    strcpy(chain.name, "test_chain");
    chain.modules[0] = 4;
    chain.modules[1] = 5;
    chain.modules[2] = 6;
    chain.stage_count = 3;
    m = binary_msg(MSG_NOTIFY, &chain, sizeof(chain));
    assert(pipelines_handle_message(&m) == 0);
    assert(pipelines->chain_count == 6);
    assert(pipelines->chains[5].stage_count == 3);
    assert(pipelines->chains[5].execution_count == 0);
    assert(pipelines->chains[5].current_stage == 0);
    assert(pipelines->chains[5].last_execution == 0);
    assert(pipelines->chains[5].throughput == 0.0f);
    assert(pipelines_handle_message(&m) == -1); /* duplicate */
    PipelinesCreateMsg badchain = chain;
    strcpy(badchain.name, "other_chain");
    badchain.stage_count = MAX_STAGES_PER_PIPELINE + 1;
    m = binary_msg(MSG_NOTIFY, &badchain, sizeof(badchain));
    assert(pipelines_handle_message(&m) == -1);
    badchain.stage_count = 2;
    badchain.modules[4] = 7; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &badchain, sizeof(badchain));
    assert(pipelines_handle_message(&m) == -1);
    m = binary_msg(MSG_BROADCAST, &chain, sizeof(chain));
    assert(pipelines_handle_message(&m) == -1);
    assert(pipelines->chain_count == 6);
    assert(pipelines_execute(pipelines, "test_chain") == -1);
    assert(pipelines_execute(pipelines, "nope") == -1);
    assert(pipelines->chains[5].execution_count == 0);
    assert(pipelines->chains[5].current_stage == 0);
    assert(pipelines_rotate(pipelines) == 1);
    assert(pipelines->active_chain == 1);
    assert(pipelines->last_rotation != 0);

    /* No drift: 200 ticks per module move nothing. */
    int ipc_count = ipc->channel_count;
    int ports_count = ports->port_count;
    int pipe_count = pipe->pipe_count;
    int conn_count = pipes->connection_count;
    int pl_count = pipeline->pipeline_count;
    int chain_count = pipelines->chain_count;
    int active_chain = pipelines->active_chain;
    for (int i = 0; i < 200; i++) {
        ipc_run(ipc);
        ports_run(ports);
        pipes_run(pipe);
        pipes_connection_run(pipes);
        pipeline_run(pipeline);
        pipelines_run(pipelines);
    }
    assert(ipc->channel_count == ipc_count);
    assert(ports->port_count == ports_count);
    assert(pipe->pipe_count == pipe_count);
    assert(pipes->connection_count == conn_count);
    assert(pipeline->pipeline_count == pl_count);
    assert(pipeline->active_pipeline == 0);
    assert(pipeline->last_execution == 0);
    assert(pipelines->chain_count == chain_count);
    assert(pipelines->active_chain == active_chain);
    for (int i = 0; i < pipelines->chain_count; i++) {
        assert(pipelines->chains[i].execution_count == 0);
        assert(pipelines->chains[i].throughput == 0.0f);
    }

    printf("ipc handler tests passed\n");
    return 0;
}
