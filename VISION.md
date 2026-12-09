# AGI Research Vision and Project Charter

## Why this repository exists

This repository is the research and engineering home for **AGI: a self-contained, neutral, self-improving, modular Artificial General Intelligence**. These four properties define the intended system and guide every architectural decision. The current software remains a research prototype; this charter describes its direction, not an assertion that general intelligence or the complete improvement loop already exists.

The repository is simultaneously:

- a place to preserve the creator's ideas so they are not lost across conversations, agents, experiments, and partial implementations;
- a coherent map of a deliberately plural research landscape;
- a working engineering substrate on which small, testable capabilities can be built;
- an invitation for human and AI collaborators to contribute original ideas, criticism, experiments, and alternative architectures;
- a record of how the project changes its mind in response to evidence.

The repository is not required to contain AGI today to be valuable. Its immediate success criterion is to make the vision legible, preserve the mosaic of ideas, expose relationships and tensions between them, and make the next experiment easier to conduct.

## North-star objective

Develop a self-contained, neutral, self-improving, modular Artificial General Intelligence: a system able to build and use increasingly general knowledge and capabilities across domains, while remaining locally operable, inspectable, adaptable, and independent of any single model provider or platform.

The system's primary durable asset should be structured, revisable knowledge with provenance, context, evidence, uncertainty, and history. It should improve by discovering gaps, forming hypotheses, testing predictions and candidate changes, and incorporating validated results—not by treating one scalar reward or one model's output as universal truth.

This is the north-star objective, not a claim that the current software is generally intelligent. The project must distinguish aspiration, hypothesis, prototype, measured capability, and independently replicated result.

## Founding principles

1. **Preserve the mosaic.** Do not erase an idea merely because it does not fit the current architecture. Give it a home, provenance, status, and links to related or conflicting ideas.
2. **Interlock without forcing uniformity.** Ideas should connect through explicit interfaces and shared concepts where justified. Some pieces may remain independent, partially compatible, or contradictory.
3. **Make assumptions visible.** Record what is observed, what is inferred, what is hypothesized, and what remains unknown.
4. **Invite independent creation.** Agents and people may propose alternatives, challenge premises, and introduce new disciplines or mathematical frameworks.
5. **Prefer evidence over consensus.** Consensus can prioritize experiments; it cannot establish truth. Preserve minority objections and unresolved disagreement.
6. **Self-containment.** The core should build and provide useful local behavior without mandatory hosted services, credentials, proprietary runtimes, or network access. Hardware and operating-system specifics belong behind platform interfaces.
7. **Keep the core small.** The trusted runtime should remain lean, understandable, and replaceable. Complex research belongs in isolated experiments until it earns promotion.
8. **Remain model-neutral.** Language models and other AI systems may be useful collaborators or optional capabilities, but no single pretrained model or vendor defines the intelligence architecture.
9. **Improve reversibly.** Experiments must be reproducible, bounded, reviewed, and rollbackable. A candidate must not grant itself authority.
10. **Measure capabilities.** Claims must be tied to tasks, baselines, failure cases, and reproducible evidence.
11. **Stay intellectually open.** The founding inspirations are starting points, not mandatory answers. Evidence may lead beyond them.

## Inspiration domains

These are research lenses, not requirements that every subsystem imitate nature.

- **Mathematics:** symmetry and group actions, invariants, topology, graph theory, information theory, optimization, dynamical systems, probability, formal logic, and computation.
- **Physics:** conservation, locality, scale, emergence, constraints, thermodynamics, and dynamical interaction where the mapping to computation is precise and testable.
- **Fractal and recursive structures:** hierarchical composition, self-similarity, repeated motifs, multi-scale representations, and recursive refinement.
- **Atomic and interlocking structures:** small units with explicit interfaces, composability, compatibility rules, local behavior, and emergent organization. “Atomic” is an architectural analogy, not a claim that software modules literally behave like physical atoms.
- **Neuroscience:** memory consolidation, attention, predictive processing, plasticity, associative learning, embodied perception, and coordination, translated into computational hypotheses rather than superficial brain terminology.
- **Modern AI:** representation learning, world models, search, reinforcement learning, sparse computation, state-space methods, multimodal systems, neuro-symbolic methods, and multi-agent collaboration. These remain optional, swappable techniques.
- **Collective intelligence:** independent proposals, critique, debate, evidence aggregation, and explicit management of uncertainty and disagreement.

## What the project is not

- It is not currently an AGI system.
- It is not a wrapper around one foundation model.
- It is not committed to reproducing the human brain or the laws of physics literally.
- It is not a popularity contest in which the majority opinion becomes fact.
- It is not permission for software agents to modify trusted code, objectives, credentials, or safeguards without review.
- It is not a requirement that every idea be implemented. Some ideas should remain documented hypotheses until a useful experiment is possible.

## How to read the repository

- Vision documents describe purpose and values.
- Research documents describe hypotheses, questions, evidence, and proposed experiments.
- Architecture documents describe intended system boundaries and contracts.
- Source code describes what is actually implemented.
- Tests describe the behavior that is currently verified.
- Evaluation records describe measured outcomes and limitations.
- Decision records explain why important choices were made and what would justify revisiting them.

When these sources disagree, do not silently assume the most ambitious document is true. Prefer executable tests and current implementation evidence for claims about behavior, and preserve the discrepancy as work to resolve.

## Contribution invitation

A useful contribution does not need to agree with the current direction. It should make its assumptions explicit, identify the problem it addresses, compare alternatives, provide a testable proposal, and state what evidence would change the contributor's mind.

The goal is not to make every puzzle piece fit immediately. The goal is to label the pieces accurately, discover real connections, and build reliable interlocks where they are earned.
