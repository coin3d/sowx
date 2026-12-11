"""Coin types shared with the installed pivy.coin (gate of WP0-A)."""
from pivy import coin

import coin_share


def test_node_passes_without_conversion():
    node = coin.SoCone()
    node.ref()
    before = node.getRefCount()
    assert coin_share.type_name(node) == "Cone"
    back = coin_share.touch(node)
    assert isinstance(back, coin.SoCone)
    assert back == node
    assert node.getRefCount() == before == coin_share.refcount(node)
    node.unref()


def test_separator_keeps_children():
    root = coin.SoSeparator()
    root.addChild(coin.SoCube())
    back = coin_share.touch(root)
    assert isinstance(back, coin.SoSeparator)
    assert back.getNumChildren() == 1
    assert isinstance(back.getChild(0), coin.SoCube)
