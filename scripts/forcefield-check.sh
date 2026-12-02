#!/bin/bash
# ForcefieldAi9 local check: compile + run simulation smoke test
set -e
cd "$(dirname "$0")/.."
echo "Compiling forcefield.cpp..."
g++ -std=c++17 -Wall -Wextra -o forcefield_test forcefield.cpp
echo "Running simulation..."
./forcefield_test > run.log
grep -q "N-DIMENSIONAL FORCE FIELD SYSTEM v2.0" run.log
grep -q "Simulation complete. Final time: 1.00" run.log
grep -q "Particles: 3" run.log
echo "All ForcefieldAi9 checks passed."

echo "Character chat test: talk to the Fieldkeeper..."
WORKDIR=$(mktemp -d)
cp forcefield_test "$WORKDIR/ff"
cd "$WORKDIR"
printf 'my name is Saul\nremember Saul likes 5 dimensions\nremember the test fact about vortices\nwhat is my name\nwhat do you remember\nwhat time is it\nwho are you\nwhat is forcefield\nwhat is foxmail\ngravity is the strongest force\nwhat is the capital of Zorblax\nwhat is the weather today\nlist fields\nlist particles\nparticle 1\nstep 10\ntotal energy\nstatus\nreset\nforget test fact about vortices\nwhat do you remember\nrun simulation\nexit\n' | timeout 60 ./ff chat > chat.log 2>&1
chatcheck() {
  if ! grep -q "$1" chat.log; then
    echo "FAIL: chat output missing: $1"
    exit 1
  fi
}
chatcheck "Talking with the Fieldkeeper"
chatcheck "Nice to meet you, Saul"
chatcheck "Your name is Saul"
chatcheck "Saul likes 5 dimensions"
chatcheck "The current local time is"
chatcheck "I am the Fieldkeeper, the AI character of ForceFieldAI9"
chatcheck "3 particles in 5 dimensions through 5 fields"
chatcheck "FoxMail is Saul's real"
chatcheck "I disagree"
chatcheck "I do not know that yet. I will not guess."
chatcheck "cannot fetch live weather"
chatcheck "HyperSphericalField"
chatcheck "Particle 1: position (5.000, 0.000, 0.000, 0.000, 0.000)"
chatcheck "Stepped 10 steps. Simulation time is now 0.010"
chatcheck "Total kinetic energy"
chatcheck "Field status: simulation time 0.01, 3 particles, 5 fields"
chatcheck "Simulation reset to the start"
chatcheck "Forgot 1 memory"
chatcheck "N-DIMENSIONAL FORCE FIELD SYSTEM v2.0"
chatcheck "Simulation complete. Final time: 1.00"
chatcheck "Goodbye"
grep -q "test fact about vortices" forcefield_memory.txt && { echo "FAIL: forgotten memory still in forcefield_memory.txt"; exit 1; }
grep -q "Saul likes 5 dimensions" forcefield_memory.txt || { echo "FAIL: kept memory missing from forcefield_memory.txt"; exit 1; }
echo "Character chat checks OK (21 output checks, memory file verified)."

echo "Character memory across runs..."
printf 'what is my name\nwhat do you remember\nexit\n' | timeout 20 ./ff chat > chat2.log 2>&1
grep -q "Hello, Saul" chat2.log || { echo "FAIL: second run did not greet Saul by name"; exit 1; }
grep -q "Your name is Saul" chat2.log || { echo "FAIL: second run did not recall the name"; exit 1; }
grep -q "Saul likes 5 dimensions" chat2.log || { echo "FAIL: second run did not recall the fact"; exit 1; }
echo "Memory-across-runs checks OK (3 checks)."
rm -rf "$WORKDIR"
echo "All ForceFieldAI9 character checks passed."
