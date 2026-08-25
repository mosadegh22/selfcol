"""Run in mayapy after placing the built plug-in on MAYA_PLUG_IN_PATH."""

import maya.standalone
maya.standalone.initialize(name="python")

import maya.cmds as cmds

cmds.loadPlugin("selfcol")
mesh, _ = cmds.polySphere(name="selfColSmokeMesh")
nodes = cmds.deformer(mesh, type="selfCollisionDeformer")
assert len(nodes) == 1
assert cmds.nodeType(nodes[0]) == "selfCollisionDeformer"
assert cmds.attributeQuery("collisionRadius", node=nodes[0], exists=True)
assert cmds.attributeQuery("iterations", node=nodes[0], exists=True)
assert cmds.attributeQuery("stiffness", node=nodes[0], exists=True)
print("SelfCol smoke test passed.")
