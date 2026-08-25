"""Small Maya-side helpers for the SelfCol plug-in."""

from __future__ import annotations

import maya.cmds as cmds

PLUGIN_NAME = "selfcol"
NODE_TYPE = "selfCollisionDeformer"


def load() -> None:
    if not cmds.pluginInfo(PLUGIN_NAME, query=True, loaded=True):
        cmds.loadPlugin(PLUGIN_NAME)


def create(mesh: str | None = None) -> str:
    load()
    target = mesh or (cmds.ls(selection=True, long=True, type="transform") or [None])[0]
    if not target:
        raise RuntimeError("Select a polygon mesh transform or pass its name.")
    return cmds.deformer(target, type=NODE_TYPE, name="selfCollision#")[0]
