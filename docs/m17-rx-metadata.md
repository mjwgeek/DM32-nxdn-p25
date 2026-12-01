# M17 receive display fix

Companion source patch for [upstream issue #187](https://github.com/donttellmeimcute/DM32-nxdn-p25/issues/187). Independent of Classic UI and P25 changes.

The patch shows decoded M17 source and destination callsigns and the received CAN on Home. It also displays the source in dual watch and adds large-text handling. It changes the UI, not the RF decoder.

## Apply and test

This patch is based on the assembled Full/D-STAR tree of Lyra revision 785576ea. The simulator context differs in the no-D-STAR assembly, so do not automatically apply this patch to other assembled variants unchanged.

```sh
python3 tools/build_current.py --jobs 4
git -C build/current apply --check "$(pwd)/integration/current/m17-rx-metadata.patch"
git -C build/current apply "$(pwd)/integration/current/m17-rx-metadata.patch"
make -B -C build/current/tests/host uiFlowTest 'CC=cc -DCONFIG_UI_KAWAII=1 -DCONFIG_FONT_AA=1 -DCONFIG_FONT_BIG=1'
build/current/tests/host/uiFlowTest --m17-metadata
```

Then rebuild the Full firmware with the same target configuration used by tools/build_current.py, without rerunning its prepare step (which resets the assembled tree). The M17-only source patch passed all eight focused simulator cases (six styles/geometries plus large text and dual watch); a previously combined test firmware with this M17 implementation was confirmed working on a physical radio. No factory assets or codec binaries are included.
