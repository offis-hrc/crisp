# run

```bash
python -m mujoco.viewer --mjcf=hello.xml
```

Position 0.7052  0  0.006
Position -0.7052  0  -0.006

# Hand naming scheme

**Mocap Body for Hand**
- ``controller_{side}_mocap_{clientid}``

**Collision Body for Hand**
- ``controller_{side}_collision_{clientid}``