#!/usr/bin/env perl

# Verifies that the node tag numbers in the generated srcdata enum_defs.json
# match the ones gen_node_support.pl itself wrote to nodetags.h. The srcdata
# generator (LibpgQuery::NodeSupport::Srcdata) assigns the numbers using its
# own copy of Postgres' numbering logic, so this guards against the two
# getting out of sync, e.g. after a Postgres version update.
#
# Usage: verify_nodetags.pl <nodetags.h> <enum_defs.json>

use strict;
use warnings FATAL => 'all';
use JSON::PP;

die "Usage: $0 <nodetags.h> <enum_defs.json>\n" unless @ARGV == 2;
my ($nodetags_h, $enum_defs_json) = @ARGV;

open my $h, '<', $nodetags_h or die "could not open $nodetags_h: $!";
my %tags;
while (<$h>)
{
	$tags{$1} = $2 while /\b(T_\w+) = (-?\d+)/g;
}
close $h;
die "no node tags found in $nodetags_h\n" unless %tags;

open my $j, '<', $enum_defs_json or die "could not open $enum_defs_json: $!";
my $defs = decode_json(do { local $/; <$j> });
close $j;

my ($nodetag_enum) = map { $_->{NodeTag} } grep { $_->{NodeTag} } values %$defs;
die "no NodeTag enum found in $enum_defs_json\n" unless $nodetag_enum;

# T_Invalid is declared in nodes.h, not in the generated nodetags.h
my @members = grep { $_->{name} ne 'T_Invalid' } @{ $nodetag_enum->{values} };

die "node tag count mismatch: nodetags.h has "
  . keys(%tags)
  . ", enum_defs.json has "
  . @members . "\n"
  if keys(%tags) != @members;

foreach my $m (@members)
{
	die "node tag $m->{name} missing from nodetags.h\n"
	  unless exists $tags{ $m->{name} };
	die "node tag value mismatch for $m->{name}: "
	  . "enum_defs.json has $m->{value}, nodetags.h has $tags{$m->{name}}\n"
	  if $tags{ $m->{name} } != $m->{value};
}
