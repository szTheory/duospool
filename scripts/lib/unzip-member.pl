#!/usr/bin/env perl
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# unzip-member.pl - the safe archive lister and single-member extractor of the owner-library lane
# (plan 59-01; OWN-01; T-59-01, T-59-02). It reads an archive with the core IO::Uncompress::Unzip
# module only; it never interpolates a member name into a shell command.
#
# usage: unzip-member.pl --list ARCHIVE
#        unzip-member.pl --extract ARCHIVE --member NAME --dest DIR
#
# --list prints one tab-separated line per member: name<TAB>size<TAB>type, where type is regular or
# directory (a name ending in '/'). The size is the uncompressed byte count the helper reads for that
# member. A directory entry is reported, not refused, so a normal archive with folder entries lists.
#
# --extract writes exactly one regular member under DIR, creating parent directories only inside
# DIR. The caller owns DIR and deletes it after the row; the helper writes the member as a regular
# file with O_CREAT|O_EXCL, never through a shell and never as a filesystem symlink. A directory
# member is refused as an extraction target.
#
# A member name that is absolute, has a '..' or '.' component, has an empty component ('//'),
# contains a backslash, contains '::' or a control character is refused before any write with exit 2
# and one line
#   UNZIP_REFUSED reason=<token> evidence=none
# A duplicate member name is refused. Both modes cap any member at 64 MiB and the summed total at
# 256 MiB (checked as it grows, before any target is written) and refuse a member count above
# 100000, so --list cannot be used to decompress an unbounded archive.
#
# Limitation: IO::Uncompress::Unzip does not expose external attributes, so symlink detection is out
# of scope. A symlink entry is materialised as its target text, never as a filesystem symlink.
#
# exit: 0 success | 2 usage, an unsafe archive or member, or an over-cap archive | 1 an I/O failure
use strict;
use warnings;
use IO::Uncompress::Unzip qw($UnzipError);
use File::Path qw(make_path);
use File::Spec;
use Fcntl qw(O_WRONLY O_CREAT O_EXCL);

my $MAX_MEMBER  = 64 * 1024 * 1024;
my $MAX_TOTAL   = 256 * 1024 * 1024;
my $MAX_MEMBERS = 100000;

sub refuse {
    my ($reason) = @_;
    print "UNZIP_REFUSED reason=$reason evidence=none\n";
    exit 2;
}

sub usage { refuse('usage') }

sub unsafe_reason {
    my ($name) = @_;
    return 'empty'            if $name eq '';
    return 'absolute'         if $name =~ m{^/} || $name =~ m{^[A-Za-z]:[\\/]};
    return 'backslash'        if $name =~ /\\/;
    return 'member_separator' if $name =~ /::/;
    return 'control_char'     if $name =~ /[\x00-\x1f\x7f]/;
    return 'empty_component'  if $name =~ m{//};
    return 'dot_component'    if $name =~ m{(?:^|/)\.(?:/|$)};
    for my $part (split m{/}, $name) {
        return 'parent_component' if $part eq '..';
    }
    return '';
}

# scan_archive FILE CAPTURE_NAME: read every stream once. Returns the member list
# ([name, size, type]), the summed uncompressed size and the captured bytes of CAPTURE_NAME (undef
# when it is absent). An unsafe member anywhere in the archive is a hard refusal.
sub scan_archive {
    my ($file, $capture_name) = @_;
    my $z = IO::Uncompress::Unzip->new($file) or refuse('unreadable');
    my @members;
    my %seen;
    my $total = 0;
    my $captured;
    my $status = 1;
    while ($status > 0) {
        my $header = $z->getHeaderInfo();
        refuse('read_error') unless defined $header && ref $header eq 'HASH';
        my $name = defined $header->{Name} ? $header->{Name} : '';
        my $bad = unsafe_reason($name);
        refuse($bad) if $bad ne '';
        refuse('duplicate_member') if $seen{$name}++;
        my $type = ($name =~ m{/$}) ? 'directory' : 'regular';
        my $count = 0;
        my $data = '';
        while (1) {
            my $n = $z->read(my $buf);
            refuse('read_error') if !defined $n;
            last if $n == 0;
            $count += $n;
            refuse('member_too_large') if $count > $MAX_MEMBER;
            if (defined $capture_name && $name eq $capture_name) {
                $data .= $buf;
            }
        }
        push @members, [$name, $count, $type];
        refuse('too_many_members') if @members > $MAX_MEMBERS;
        $total += $count;
        refuse('archive_too_large') if $total > $MAX_TOTAL;
        $captured = $data if defined $capture_name && $name eq $capture_name;
        $status = $z->nextStream();
        refuse('read_error') if $status < 0;
    }
    $z->close();
    return (\@members, $total, $captured);
}

# write_member DEST NAME DATA: write the captured bytes as one regular file inside DEST.
sub write_member {
    my ($dest, $name, $data) = @_;
    my @parts = split m{/}, $name;
    my $target = File::Spec->catfile($dest, @parts);
    my $abs_dest = File::Spec->rel2abs($dest);
    my $abs_target = File::Spec->rel2abs($target);
    refuse('escape')
        unless $abs_target eq $abs_dest || index($abs_target, $abs_dest . '/') == 0;
    if (@parts > 1) {
        my @dirs = @parts;
        pop @dirs;
        make_path(File::Spec->catdir($dest, @dirs));
    }
    sysopen(my $out, $target, O_WRONLY | O_CREAT | O_EXCL, 0644) or refuse('write');
    print {$out} $data or refuse('write');
    close $out or refuse('write');
}

my $mode = shift @ARGV // '';
my ($archive, $member, $dest) = ('', '', '');
if ($mode eq '--list') {
    $archive = shift @ARGV // usage();
    usage() if @ARGV;
} elsif ($mode eq '--extract') {
    while (@ARGV) {
        my $arg = shift @ARGV;
        if    ($arg eq '--archive') { $archive = shift @ARGV // usage() }
        elsif ($arg eq '--member')  { $member  = shift @ARGV // usage() }
        elsif ($arg eq '--dest')    { $dest    = shift @ARGV // usage() }
        elsif ($archive eq '')      { $archive = $arg }
        else                        { usage() }
    }
    usage() unless $archive ne '' && $member ne '' && $dest ne '';
} else {
    usage();
}

if ($mode eq '--list') {
    my ($members) = scan_archive($archive, undef);
    for my $m (@$members) {
        printf "%s\t%d\t%s\n", $m->[0], $m->[1], $m->[2];
    }
    exit 0;
}

my $bad = unsafe_reason($member);
refuse($bad) if $bad ne '';
my ($members, $total, $data) = scan_archive($archive, $member);
refuse('archive_too_large') if $total > $MAX_TOTAL;
my ($found) = grep { $_->[0] eq $member } @$members;
refuse('member_absent') unless $found;
refuse('directory') if $found->[2] eq 'directory';
refuse('member_too_large') if $found->[1] > $MAX_MEMBER;
write_member($dest, $member, defined $data ? $data : '');
exit 0;
