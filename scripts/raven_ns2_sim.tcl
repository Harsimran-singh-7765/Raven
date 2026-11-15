# ==============================================================================
# RAVEN Project: NS-2 Multi-Subnet Simulation Script
# Models Subnets A (Clients), B (Server), C (Workers) joined by Router R1
# Reference: Section 8 & Section 11 of RAVEN CN PBL Synopsis
# ==============================================================================

# Create simulator instance
set ns [new Simulator]

# Open the NAM trace file and simulation trace file
set nf [open raven_trace.nam w]
$ns namtrace-all $nf
set tf [open raven_trace.tr w]
$ns trace-all $tf

# Define colors for different traffic flows
$ns color 1 Blue    ;# Client SUBMIT traffic
$ns color 2 Green   ;# Worker FETCH / DONE traffic
$ns color 3 Red     ;# Worker UDP Heartbeat traffic

# ------------------------------------------------------------------------------
# 1. Topology Definition (Figure 2 in Synopsis)
# ------------------------------------------------------------------------------
# Router R1
set R1 [$ns node]
$R1 shape box
$R1 color black

# Subnet A (192.168.10.0/24): Clients
set C1 [$ns node]
set C2 [$ns node]
$C1 color blue
$C2 color blue

# Subnet B (192.168.20.0/24): RAVEN Server
set S  [$ns node]
$S shape hexagon
$S color purple

# Subnet C (192.168.30.0/24): Workers
set W1 [$ns node]
set W2 [$ns node]
set W3 [$ns node]
$W1 color darkgreen
$W2 color darkgreen
$W3 color darkgreen

# ------------------------------------------------------------------------------
# 2. Links and Subnet Routing Parameters
# ------------------------------------------------------------------------------
# Subnet A to Router (Clients): 100Mb, 2ms, DropTail
$ns duplex-link $C1 $R1 100Mb 2ms DropTail
$ns duplex-link $C2 $R1 100Mb 2ms DropTail

# Subnet B to Router (Server): 1Gb, 1ms, DropTail
$ns duplex-link $S  $R1 1Gb 1ms DropTail

# Subnet C to Router (Workers): 100Mb, 5ms, DropTail
$ns duplex-link $W1 $R1 100Mb 5ms DropTail
$ns duplex-link $W2 $R1 100Mb 5ms DropTail
$ns duplex-link $W3 $R1 100Mb 5ms DropTail

# Layout orientations for NAM visualization
$ns duplex-link-op $C1 $R1 orient right-down
$ns duplex-link-op $C2 $R1 orient right-up
$ns duplex-link-op $S  $R1 orient down
$ns duplex-link-op $W1 $R1 orient left-up
$ns duplex-link-op $W2 $R1 orient left
$ns duplex-link-op $W3 $R1 orient left-down

# ------------------------------------------------------------------------------
# 3. Agent & Traffic Configuration
# ------------------------------------------------------------------------------

# Client 1 -> Server (TCP Job Submissions)
set tcp_c1 [new Agent/TCP]
$tcp_c1 set fid_ 1
$ns attach-agent $C1 $tcp_c1
set sink_s1 [new Agent/TCPSink]
$ns attach-agent $S $sink_s1
$ns connect $tcp_c1 $sink_s1

set ftp_c1 [new Application/FTP]
$ftp_c1 attach-agent $tcp_c1

# Server -> Worker 1 (TCP Job Dispatch)
set tcp_w1 [new Agent/TCP]
$tcp_w1 set fid_ 2
$ns attach-agent $S $tcp_w1
set sink_w1 [new Agent/TCPSink]
$ns attach-agent $W1 $sink_w1
$ns connect $tcp_w1 $sink_w1

set ftp_w1 [new Application/FTP]
$ftp_w1 attach-agent $tcp_w1

# Worker 1 -> Server (UDP Heartbeats every 1 second)
set udp_w1 [new Agent/UDP]
$udp_w1 set fid_ 3
$ns attach-agent $W1 $udp_w1
set null_s [new Agent/Null]
$ns attach-agent $S $null_s
$ns connect $udp_w1 $null_s

set cbr_hb [new Application/Traffic/CBR]
$cbr_hb set packetSize_ 64
$cbr_hb set interval_ 1.0
$cbr_hb attach-agent $udp_w1

# ------------------------------------------------------------------------------
# 4. Simulation Schedule & Link Failure Scenario (E4)
# ------------------------------------------------------------------------------
$ns at 0.5 "$cbr_hb start"
$ns at 1.0 "$ftp_c1 start"
$ns at 1.2 "$ftp_w1 start"

# Simulate link failure on Worker 1 at 3.0s and recovery at 5.0s (Experiment E4)
$ns rtmodel-at 3.0 down $W1 $R1
$ns rtmodel-at 5.0 up   $W1 $R1

$ns at 7.0 "$ftp_c1 stop"
$ns at 7.0 "$ftp_w1 stop"
$ns at 7.5 "$cbr_hb stop"

# ------------------------------------------------------------------------------
# 5. Finish Procedure
# ------------------------------------------------------------------------------
proc finish {} {
    global ns nf tf
    $ns flush-trace
    close $nf
    close $tf
    puts "RAVEN NS-2 simulation completed. Trace saved to raven_trace.tr"
    exit 0
}

$ns at 8.0 "finish"

# Run simulation
$ns run

