package grocksdb

import (
	"bytes"
	"fmt"
	"runtime"
	"testing"

	"github.com/stretchr/testify/require"
)

func TestCompactionFilter(t *testing.T) {
	t.Parallel()

	var (
		changeKey    = []byte("change")
		changeValOld = []byte("old")
		changeValNew = []byte("new")
		deleteKey    = []byte("delete")
	)
	db := newTestDB(t, func(opts *Options) {
		opts.SetCompactionFilter(&mockCompactionFilter{
			filter: func(_ int, key, val []byte) (remove bool, newVal []byte) {
				if bytes.Equal(key, changeKey) {
					return false, changeValNew
				}
				if bytes.Equal(key, deleteKey) {
					return true, val
				}
				t.Errorf("key %q not expected during compaction", key)
				return false, nil
			},
		})
	})
	defer db.Close()

	// insert the test keys
	wo := NewDefaultWriteOptions()
	require.Nil(t, db.Put(wo, changeKey, changeValOld))
	require.Nil(t, db.Put(wo, deleteKey, changeValNew))

	// trigger a compaction
	db.CompactRange(Range{})
	require.NoError(t, db.SuggestCompactRange(Range{}))

	// ensure that the value is changed after compaction
	ro := NewDefaultReadOptions()
	v1, err := db.Get(ro, changeKey)
	defer v1.Free()
	require.Nil(t, err)
	require.EqualValues(t, v1.Data(), changeValNew)

	// ensure that the key is deleted after compaction
	v2, err := db.Get(ro, deleteKey)
	require.Nil(t, err)
	require.Nil(t, v2.Data())
}

func TestCompactionFilterNewValues(t *testing.T) {
	t.Parallel()

	const numKeys = 200
	newVal := func(i int) []byte {
		// Vary the length so each call frees a previous value of a different size.
		return bytes.Repeat([]byte(fmt.Sprintf("v%d-", i)), 1+i%37)
	}

	db := newTestDB(t, func(opts *Options) {
		opts.SetMaxSubcompactions(4)
		opts.SetCompactionFilter(&mockCompactionFilter{
			filter: func(_ int, key, _ []byte) (bool, []byte) {
				var i int
				if _, err := fmt.Sscanf(string(key), "key%06d", &i); err != nil {
					t.Errorf("unexpected key %q", key)
					return false, nil
				}
				// The returned slice is unreachable once Filter returns.
				v := newVal(i)
				if i%20 == 0 {
					runtime.GC()
				}
				return false, v
			},
		})
	})
	defer db.Close()

	wo := NewDefaultWriteOptions()
	for i := 0; i < numKeys; i++ {
		require.NoError(t, db.Put(wo, []byte(fmt.Sprintf("key%06d", i)), []byte("old")))
	}
	db.CompactRange(Range{})

	ro := NewDefaultReadOptions()
	for i := 0; i < numKeys; i++ {
		v, err := db.GetBytes(ro, []byte(fmt.Sprintf("key%06d", i)))
		require.NoError(t, err)
		require.Equal(t, newVal(i), v, "key%06d", i)
	}
}

type mockCompactionFilter struct {
	filter func(level int, key, val []byte) (remove bool, newVal []byte)
}

func (m *mockCompactionFilter) Name() string { return "grocksdb.test" }

func (m *mockCompactionFilter) Filter(level int, key, val []byte) (bool, []byte) {
	return m.filter(level, key, val)
}

func (m *mockCompactionFilter) SetIgnoreSnapshots(value bool) {
}

func (m *mockCompactionFilter) Destroy() {}
