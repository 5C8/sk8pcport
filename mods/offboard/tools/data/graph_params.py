"""Which attribute keys each Skate 1 graph class reads (lane F, best effort).

Session 30: read from the checked-in tables (graph_tables.py, tables/skate1_*); the source scan that makes them
(graph_tables.py --write / --check) is the one this module ran before:
for every class registered with RegisterNewClass<Class>("Name") in the Skate1PC source, the keys read inside that
class's body (from "class Class" to the next class definition at the start of a line, plus out-of-class
Class::Func bodies) through attr.GetString / GetFloat / GetBool / GetInt / GetVector / HasAttribute("key").
Keys read by shared helpers outside the class (e.g. the transition parameters of PlayAnimation, read by a helper)
are covered by the FILE-level fallback: keys read anywhere in the file are reported as "file".
The attribute map is an eastl::map<string,string>: keys are case-sensitive.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import graph_tables as T  # noqa: E402


def skate1_class_keys():
    """{(kind, lower name): {"class": set(keys), "file": set(keys), "src": file}}"""
    return T.skate1_class_keys()


def core_keys():
    """Keys the state-graph core reads for every condition / behaviour (StateBase, StateCondition,
    StateComparisonCondition, StateBehaviour, ...: sk8/code/state/*.cpp, not content/)."""
    return T.core_keys()


def state_ref_classes():
    """{(kind, lower name): key} for registered classes whose body resolves an attribute as a state name
    with State::Find in Process (e.g. InStateForTime / CurrentState / LastState "state"; asserts if
    unresolved)."""
    return T.state_ref_classes()
